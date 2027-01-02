#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <tchar.h>
#include <stdint.h>
#include <stddef.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <Common.h>
#include "argos/argos_abi.h"
#include "argos_capture_direction_internal.h"
#include "argos_engine_internal.h"

/* Import only the SDK's documented C exports; do not depend on its C++ class ABI. */
HANDLE __stdcall OpenFilterDriver(const TCHAR* driver_name);
VOID __stdcall CloseFilterDriver(HANDLE driver);
DWORD __stdcall GetDriverVersion(HANDLE driver);
BOOL __stdcall GetTcpipBoundAdaptersInfo(HANDLE driver, PTCP_AdapterList adapters);
BOOL __stdcall SetAdapterMode(HANDLE driver, PADAPTER_MODE mode);
BOOL __stdcall SetPacketEvent(HANDLE driver, HANDLE adapter, HANDLE event_handle);
BOOL __stdcall ReadPackets(HANDLE driver, PETH_M_REQUEST request);

#define ARGOS_NDIS_BATCH_SIZE 64U

struct argos_capture {
  HANDLE driver;
  HANDLE adapter;
  HANDLE event_handle;
  HANDLE worker;
  volatile LONG stop_requested;
  volatile LONG64 packets_delivered;
  volatile LONG64 bytes_delivered;
  argos_engine* engine;
  BOOL engine_reference_held;
  argos_packet_callback callback;
  void* user_data;
  PETH_M_REQUEST request;
  PINTERMEDIATE_BUFFER buffers;
};

static uint64_t capture_timestamp_ns(void) {
  FILETIME file_time;
  ULARGE_INTEGER ticks;
  GetSystemTimeAsFileTime(&file_time);
  ticks.LowPart = file_time.dwLowDateTime;
  ticks.HighPart = file_time.dwHighDateTime;
  /* FILETIME is 100 ns ticks since 1601-01-01; return Unix epoch nanoseconds. */
  return ticks.QuadPart >= 116444736000000000ULL
      ? (ticks.QuadPart - 116444736000000000ULL) * 100ULL : 0;
}

static DWORD WINAPI capture_worker(LPVOID context) {
  struct argos_capture* capture = (struct argos_capture*)context;
  while (InterlockedCompareExchange(&capture->stop_requested, 0, 0) == 0) {
    const DWORD wait_result = WaitForSingleObject(capture->event_handle, 250);
    if (InterlockedCompareExchange(&capture->stop_requested, 0, 0) != 0) break;
    if (wait_result == WAIT_TIMEOUT) continue;
    if (wait_result != WAIT_OBJECT_0) break;

    capture->request->dwPacketsSuccess = 0;
    if (!ReadPackets(capture->driver, capture->request)) break;
    const DWORD count = capture->request->dwPacketsSuccess;
    if (count > ARGOS_NDIS_BATCH_SIZE) break;
    for (DWORD i = 0; i < count; ++i) {
      const INTERMEDIATE_BUFFER* packet = &capture->buffers[i];
      if (packet->m_Length == 0 || packet->m_Length > sizeof(packet->m_IBuffer)) continue;
      InterlockedIncrement64(&capture->packets_delivered);
      InterlockedAdd64(&capture->bytes_delivered, packet->m_Length);
      if (capture->engine != NULL) {
        argos_packet_info info;
        ZeroMemory(&info, sizeof(info));
        info.struct_size = sizeof(info);
        (void)argos_engine_process_packet(capture->engine, packet->m_IBuffer,
                                          packet->m_Length, packet->m_Length, &info);
      }
      if (capture->callback != NULL) {
        capture->callback(packet->m_IBuffer, packet->m_Length, packet->m_Length,
                          capture_timestamp_ns(), capture->user_data);
      }
    }
  }
  return 0;
}

static void release_capture(struct argos_capture* capture, BOOL join_worker) {
  if (capture == NULL) return;
  if (capture->worker != NULL) {
    InterlockedExchange(&capture->stop_requested, 1);
    if (capture->event_handle != NULL) SetEvent(capture->event_handle);
    if (join_worker) {
      WaitForSingleObject(capture->worker, INFINITE);
    }
    CloseHandle(capture->worker);
  }
  if (capture->driver != NULL && capture->adapter != NULL) {
    ADAPTER_MODE mode;
    mode.hAdapterHandle = capture->adapter;
    mode.dwFlags = 0;
    (void)SetAdapterMode(capture->driver, &mode);
    (void)SetPacketEvent(capture->driver, capture->adapter, NULL);
  }
  if (capture->event_handle != NULL) CloseHandle(capture->event_handle);
  if (capture->driver != NULL) CloseFilterDriver(capture->driver);
  free(capture->request);
  free(capture->buffers);
  if (capture->engine_reference_held) {
    (void)argos_engine_capture_release_internal(capture->engine);
    capture->engine_reference_held = FALSE;
  }
  free(capture);
}

static int32_t open_matching_adapter(const char* interface_name, HANDLE* out_driver,
                                     HANDLE* out_adapter) {
  TCP_AdapterList adapters;
  HANDLE driver = OpenFilterDriver(TEXT(DRIVER_NAME_A));
  if (driver == NULL) return ARGOS_STATUS_UNSUPPORTED;
  if (GetDriverVersion(driver) == 0 || !GetTcpipBoundAdaptersInfo(driver, &adapters)) {
    CloseFilterDriver(driver);
    return ARGOS_STATUS_UNSUPPORTED;
  }
  if (adapters.m_nAdapterCount > ADAPTER_LIST_SIZE) {
    CloseFilterDriver(driver);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }
  for (DWORD i = 0; i < adapters.m_nAdapterCount; ++i) {
    adapters.m_szAdapterNameList[i][ADAPTER_NAME_SIZE - 1] = '\0';
    const char* native_name = (const char*)adapters.m_szAdapterNameList[i];
    const char* guid_name = strrchr(native_name, '\\');
    if (guid_name != NULL) ++guid_name; else guid_name = native_name;
    if (_stricmp(native_name, interface_name) == 0 ||
        _stricmp(guid_name, interface_name) == 0) {
      *out_driver = driver;
      *out_adapter = adapters.m_nAdapterHandle[i];
      return ARGOS_STATUS_OK;
    }
  }
  CloseFilterDriver(driver);
  return ARGOS_STATUS_INVALID_ARGUMENT;
}

int32_t ARGOS_CALL argos_capture_open(const char* interface_name) {
  if (interface_name == NULL || interface_name[0] == '\0') return ARGOS_STATUS_INVALID_ARGUMENT;
  HANDLE driver = NULL;
  HANDLE adapter = NULL;
  const int32_t status = open_matching_adapter(interface_name, &driver, &adapter);
  if (status == ARGOS_STATUS_OK) CloseFilterDriver(driver);
  return status;
}

static int32_t start_capture(
    const char* interface_name, const argos_capture_config* config, argos_engine* engine,
    argos_packet_callback callback, void* user_data, argos_capture** out_capture) {
  if (out_capture == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_capture = NULL;
  if (interface_name == NULL || interface_name[0] == '\0' ||
      (engine == NULL && callback == NULL))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  uint32_t capture_flags = 0;
  if (!argos_capture_config_read_flags(config, &capture_flags))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  if (capture_flags != 0) return ARGOS_STATUS_UNSUPPORTED;

  struct argos_capture* capture = (struct argos_capture*)calloc(1, sizeof(*capture));
  if (capture == NULL) return ARGOS_STATUS_INTERNAL_ERROR;
  capture->engine = engine;
  capture->callback = callback;
  capture->user_data = user_data;

  const int32_t open_status = open_matching_adapter(interface_name, &capture->driver, &capture->adapter);
  if (open_status != ARGOS_STATUS_OK) {
    free(capture);
    return open_status;
  }
  if (engine != NULL) {
    const int32_t lifetime_status = argos_engine_capture_acquire_internal(engine);
    if (lifetime_status != ARGOS_STATUS_OK) {
      release_capture(capture, FALSE);
      return lifetime_status;
    }
    capture->engine_reference_held = TRUE;
  }

  capture->event_handle = CreateEventW(NULL, FALSE, FALSE, NULL);
  capture->buffers = (PINTERMEDIATE_BUFFER)calloc(ARGOS_NDIS_BATCH_SIZE, sizeof(INTERMEDIATE_BUFFER));
  const size_t request_bytes = offsetof(ETH_M_REQUEST, EthPacket) +
      ARGOS_NDIS_BATCH_SIZE * sizeof(NDISRD_ETH_Packet);
  capture->request = (PETH_M_REQUEST)calloc(1, request_bytes);
  if (capture->event_handle == NULL || capture->buffers == NULL || capture->request == NULL) {
    release_capture(capture, FALSE);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }

  capture->request->hAdapterHandle = capture->adapter;
  capture->request->dwPacketsNumber = ARGOS_NDIS_BATCH_SIZE;
  for (DWORD i = 0; i < ARGOS_NDIS_BATCH_SIZE; ++i)
    capture->request->EthPacket[i].Buffer = &capture->buffers[i];

  if (!SetPacketEvent(capture->driver, capture->adapter, capture->event_handle)) {
    release_capture(capture, FALSE);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }
  ADAPTER_MODE mode;
  mode.hAdapterHandle = capture->adapter;
  /* LISTEN mode observes both directions while allowing normal stack delivery. */
  mode.dwFlags = MSTCP_FLAG_SENT_LISTEN | MSTCP_FLAG_RECV_LISTEN;
  if (!SetAdapterMode(capture->driver, &mode)) {
    release_capture(capture, FALSE);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }

  capture->worker = CreateThread(NULL, 0, capture_worker, capture, 0, NULL);
  if (capture->worker == NULL) {
    release_capture(capture, FALSE);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }
  *out_capture = capture;
  return ARGOS_STATUS_OK;
}


int32_t ARGOS_CALL argos_capture_start(
    const char* interface_name, const argos_capture_config* config,
    argos_packet_callback callback, void* user_data, argos_capture** out_capture) {
  return start_capture(interface_name, config, NULL, callback, user_data, out_capture);
}

int32_t ARGOS_CALL argos_capture_start_engine(
    const char* interface_name, const argos_capture_config* config,
    argos_engine* engine, argos_capture** out_capture) {
  if (engine == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  return start_capture(interface_name, config, engine, NULL, NULL, out_capture);
}

int32_t ARGOS_CALL argos_capture_get_stats(argos_capture* capture, argos_capture_stats* out_stats) {
  if (capture == NULL || out_stats == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  const uint32_t struct_size = out_stats->struct_size;
  const uint32_t legacy_size = (uint32_t)offsetof(argos_capture_stats, malformed_blocks);
  if (struct_size < legacy_size ||
      (struct_size > legacy_size && struct_size < sizeof(argos_capture_stats)))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  ZeroMemory(out_stats, struct_size >= sizeof(*out_stats) ? sizeof(*out_stats) : legacy_size);
  out_stats->struct_size = struct_size;
  out_stats->flags = ARGOS_CAPTURE_STATS_KERNEL_DROPS_UNAVAILABLE;
  out_stats->packets_delivered = (uint64_t)InterlockedCompareExchange64(&capture->packets_delivered, 0, 0);
  out_stats->bytes_delivered = (uint64_t)InterlockedCompareExchange64(&capture->bytes_delivered, 0, 0);
  if (struct_size >= sizeof(*out_stats)) out_stats->malformed_blocks = 0;
  return ARGOS_STATUS_OK;
}

void ARGOS_CALL argos_capture_stop(argos_capture* capture) {
  release_capture(capture, TRUE);
}
