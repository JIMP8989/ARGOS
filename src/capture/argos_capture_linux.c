#define _GNU_SOURCE
#include "argos/argos_abi.h"
#include "argos_engine_internal.h"
#include "argos_tpacket3_internal.h"
#include "argos_capture_direction_internal.h"

#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <linux/filter.h>
#include <net/if.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <unistd.h>

struct argos_capture {
  int socket_fd;
  void* ring;
  size_t ring_length;
  uint32_t block_size;
  uint32_t block_count;
  pthread_t worker;
  atomic_int stop_requested;
  atomic_uint_fast64_t packets_delivered;
  atomic_uint_fast64_t bytes_delivered;
  pthread_mutex_t stats_lock;
  int stats_lock_initialized;
  uint64_t kernel_packets;
  uint64_t kernel_drops;
  uint64_t queue_freezes;
  uint64_t malformed_blocks;
  uint32_t stats_flags;
  argos_engine* engine;
  int engine_reference_held;
  argos_packet_callback callback;
  void* user_data;
};

static void process_block(struct argos_capture* capture, uint32_t block_index) {
  uint8_t* base = (uint8_t*)capture->ring + ((size_t)block_index * capture->block_size);
  struct tpacket_block_desc* block = (struct tpacket_block_desc*)base;
  struct tpacket_hdr_v1* header = &block->hdr.bh1;
  if ((__atomic_load_n(&header->block_status, __ATOMIC_ACQUIRE) & TP_STATUS_USER) == 0)
    return;

  uint32_t offset = 0;
  uint32_t packet_count = 0;
  uint32_t block_length = 0;
  if (!argos_tpacket3_validate_block(base, capture->block_size, &offset,
                                    &packet_count, &block_length) ||
      !argos_tpacket3_validate_all_packets(base, block_length, offset,
                                           packet_count)) {
    const uint64_t rejected =
        argos_tpacket3_reject_block(base, &capture->malformed_blocks);
    if (rejected == 1 || (rejected % 1024U) == 0) {
      fprintf(stderr,
              "ARGOS: rejected malformed TPACKET_V3 block (total=%llu).\\n",
              (unsigned long long)rejected);
    }
    return;
  }

  for (uint32_t i = 0; i < packet_count; ++i) {
    const struct tpacket3_hdr* packet_header =
        (const struct tpacket3_hdr*)(base + offset);
    const uint32_t packet_data_offset = offset + packet_header->tp_mac;
    const uint32_t captured_length = packet_header->tp_snaplen;
    const uint8_t* packet_data = base + packet_data_offset;
    const uint64_t timestamp_ns =
        ((uint64_t)packet_header->tp_sec * 1000000000ULL) + packet_header->tp_nsec;
    atomic_fetch_add_explicit(&capture->packets_delivered, 1, memory_order_relaxed);
    atomic_fetch_add_explicit(&capture->bytes_delivered, captured_length, memory_order_relaxed);
    if (capture->engine != NULL) {
      argos_packet_info info;
      memset(&info, 0, sizeof(info));
      info.struct_size = sizeof(info);
      (void)argos_engine_process_packet(capture->engine, packet_data, captured_length,
                                        packet_header->tp_len, &info);
    }
    if (capture->callback != NULL) {
      capture->callback(packet_data, captured_length, packet_header->tp_len,
                        timestamp_ns, capture->user_data);
    }
    if (i + 1U < packet_count) offset += packet_header->tp_next_offset;
  }

  __atomic_store_n(&header->block_status, TP_STATUS_KERNEL, __ATOMIC_RELEASE);
}

static void* capture_worker(void* context) {
  struct argos_capture* capture = (struct argos_capture*)context;
  uint32_t block_index = 0;
  struct pollfd descriptor = { capture->socket_fd, POLLIN, 0 };
  while (!atomic_load_explicit(&capture->stop_requested, memory_order_acquire)) {
    const int result = poll(&descriptor, 1, 100);
    if (result < 0 && errno == EINTR) continue;
    if (result < 0) break;
    if (result == 0) continue;
    for (uint32_t checked = 0; checked < capture->block_count; ++checked) {
      process_block(capture, block_index);
      block_index = (block_index + 1U) % capture->block_count;
    }
  }
  return NULL;
}

static void release_capture(struct argos_capture* capture) {
  if (capture == NULL) return;
  if (capture->ring != MAP_FAILED && capture->ring != NULL)
    munmap(capture->ring, capture->ring_length);
  if (capture->socket_fd >= 0) close(capture->socket_fd);
  if (capture->stats_lock_initialized) pthread_mutex_destroy(&capture->stats_lock);
  if (capture->engine_reference_held) {
    (void)argos_engine_capture_release_internal(capture->engine);
    capture->engine_reference_held = 0;
  }
  free(capture);
}

static int32_t capture_errno_status(int error_number) {
  if (error_number == EPERM || error_number == EACCES)
    return ARGOS_STATUS_PERMISSION_DENIED;
  return ARGOS_STATUS_INTERNAL_ERROR;
}

static int attach_direction_filter(int socket_fd, uint32_t direction) {
  const int outgoing_only = direction == ARGOS_CAPTURE_FLAG_OUTGOING;
  struct sock_filter instructions[] = {
      BPF_STMT(BPF_LD | BPF_B | BPF_ABS,
               (uint32_t)(SKF_AD_OFF + SKF_AD_PKTTYPE)),
      BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, PACKET_OUTGOING,
               outgoing_only ? 1 : 0, outgoing_only ? 0 : 1),
      BPF_STMT(BPF_RET | BPF_K, 0),
      BPF_STMT(BPF_RET | BPF_K, UINT32_MAX),
  };
  struct sock_fprog program;
  program.len = (unsigned short)(sizeof(instructions) / sizeof(instructions[0]));
  program.filter = instructions;
  return setsockopt(socket_fd, SOL_SOCKET, SO_ATTACH_FILTER,
                    &program, sizeof(program));
}

static int32_t apply_capture_direction(struct argos_capture* capture,
                                        uint32_t direction) {
  if (direction == ARGOS_CAPTURE_FLAG_BOTH) return ARGOS_STATUS_OK;

  if (direction == ARGOS_CAPTURE_FLAG_OUTGOING) {
    if (attach_direction_filter(capture->socket_fd, direction) == 0)
      return ARGOS_STATUS_OK;
    const int error_number = errno;
    fprintf(stderr, "ARGOS: outgoing-only filter installation failed (errno=%d).\\n",
            error_number);
    return capture_errno_status(error_number);
  }

#ifdef PACKET_IGNORE_OUTGOING
  {
    int ignore_outgoing = 1;
    const int result = setsockopt(capture->socket_fd, SOL_PACKET,
                                  PACKET_IGNORE_OUTGOING,
                                  &ignore_outgoing, sizeof(ignore_outgoing));
    const int error_number = result == 0 ? 0 : errno;
    const int policy =
        argos_capture_ignore_outgoing_result(result, error_number, ENOPROTOOPT);
    if (policy == ARGOS_CAPTURE_FILTER_APPLIED) return ARGOS_STATUS_OK;
    if (policy == ARGOS_CAPTURE_FILTER_FATAL) {
      fprintf(stderr, "ARGOS: PACKET_IGNORE_OUTGOING failed (errno=%d).\\n",
              error_number);
      return capture_errno_status(error_number);
    }
    fprintf(stderr,
            "ARGOS: PACKET_IGNORE_OUTGOING is unsupported; trying cBPF fallback.\\n");
  }
#else
  fprintf(stderr,
          "ARGOS: PACKET_IGNORE_OUTGOING is unavailable in build headers; trying cBPF fallback.\\n");
#endif

  if (attach_direction_filter(capture->socket_fd,
                              ARGOS_CAPTURE_FLAG_INCOMING) == 0) {
    fprintf(stderr, "ARGOS: incoming-only cBPF fallback installed.\\n");
    return ARGOS_STATUS_OK;
  }

  const int fallback_error = errno;
  (void)argos_capture_fallback_filter_result(-1, &capture->stats_flags);
  fprintf(stderr,
          "ARGOS: warning: outgoing packets could not be excluded (fallback errno=%d); "
          "capture continues in degraded mode.\\n",
          fallback_error);
  return ARGOS_STATUS_OK;
}

static int32_t start_capture(const char* interface_name, const argos_capture_config* config,
                             argos_engine* engine, argos_packet_callback callback,
                             void* user_data, argos_capture** out_capture) {
  if (out_capture == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_capture = NULL;
  if (interface_name == NULL || interface_name[0] == '\0' ||
      (engine == NULL && callback == NULL))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  uint32_t capture_flags = 0;
  if (!argos_capture_config_read_flags(config, &capture_flags))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  const uint32_t direction = argos_capture_normalize_direction(capture_flags);

  const unsigned int interface_index = if_nametoindex(interface_name);
  if (interface_index == 0) return ARGOS_STATUS_INVALID_ARGUMENT;
  const long page_size = sysconf(_SC_PAGESIZE);
  if (page_size <= 0) return ARGOS_STATUS_INTERNAL_ERROR;

  const uint32_t block_size = config != NULL && config->block_size != 0
      ? config->block_size : 1U * 1024U * 1024U;
  const uint32_t block_count = config != NULL && config->block_count != 0
      ? config->block_count : 4U;
  const uint32_t frame_size = config != NULL && config->frame_size != 0
      ? config->frame_size : 4096U;
  const uint32_t retire_timeout = config != NULL && config->retire_timeout_ms != 0
      ? config->retire_timeout_ms : 64U;

  const uint64_t ring_bytes = (uint64_t)block_size * (uint64_t)block_count;
  if (block_size < (uint32_t)page_size || block_size > 64U * 1024U * 1024U ||
      block_size % (uint32_t)page_size != 0 || block_count == 0 || block_count > 64 ||
      ring_bytes > 1024ULL * 1024ULL * 1024ULL || retire_timeout > 60000U ||
      frame_size < TPACKET3_HDRLEN || frame_size % TPACKET_ALIGNMENT != 0 ||
      block_size % frame_size != 0)
    return ARGOS_STATUS_INVALID_ARGUMENT;

  struct argos_capture* capture = (struct argos_capture*)calloc(1, sizeof(*capture));
  if (capture == NULL) return ARGOS_STATUS_INTERNAL_ERROR;
  capture->socket_fd = -1;
  capture->ring = MAP_FAILED;
  capture->block_size = block_size;
  capture->block_count = block_count;
  capture->engine = engine;
  if (engine != NULL) {
    const int32_t lifetime_status = argos_engine_capture_acquire_internal(engine);
    if (lifetime_status != ARGOS_STATUS_OK) {
      free(capture);
      return lifetime_status;
    }
    capture->engine_reference_held = 1;
  }
  capture->callback = callback;
  capture->user_data = user_data;
  atomic_init(&capture->stop_requested, 0);
  atomic_init(&capture->packets_delivered, 0);
  atomic_init(&capture->bytes_delivered, 0);
  if (pthread_mutex_init(&capture->stats_lock, NULL) != 0) {
    release_capture(capture);
    return ARGOS_STATUS_INTERNAL_ERROR;
  }
  capture->stats_lock_initialized = 1;

  capture->socket_fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
  if (capture->socket_fd < 0) {
    const int status = (errno == EPERM || errno == EACCES)
        ? ARGOS_STATUS_PERMISSION_DENIED : ARGOS_STATUS_INTERNAL_ERROR;
    release_capture(capture);
    return status;
  }

  int version = TPACKET_V3;
  if (setsockopt(capture->socket_fd, SOL_PACKET, PACKET_VERSION, &version, sizeof(version)) != 0) {
    release_capture(capture); return ARGOS_STATUS_UNSUPPORTED;
  }
  struct tpacket_req3 request;
  memset(&request, 0, sizeof(request));
  request.tp_block_size = block_size;
  request.tp_block_nr = block_count;
  request.tp_frame_size = frame_size;
  request.tp_frame_nr = (block_size / frame_size) * block_count;
  request.tp_retire_blk_tov = retire_timeout;
  if (setsockopt(capture->socket_fd, SOL_PACKET, PACKET_RX_RING, &request, sizeof(request)) != 0) {
    release_capture(capture); return ARGOS_STATUS_INTERNAL_ERROR;
  }

  capture->ring_length = (size_t)block_size * block_count;
  capture->ring = mmap(NULL, capture->ring_length, PROT_READ | PROT_WRITE,
                       MAP_SHARED, capture->socket_fd, 0);
  if (capture->ring == MAP_FAILED) {
    release_capture(capture); return ARGOS_STATUS_INTERNAL_ERROR;
  }

  struct sockaddr_ll address;
  memset(&address, 0, sizeof(address));
  address.sll_family = AF_PACKET;
  address.sll_protocol = htons(ETH_P_ALL);
  address.sll_ifindex = (int)interface_index;
  if (bind(capture->socket_fd, (struct sockaddr*)&address, sizeof(address)) != 0) {
    release_capture(capture); return ARGOS_STATUS_INTERNAL_ERROR;
  }
  const int32_t direction_status =
      apply_capture_direction(capture, direction);
  if (direction_status != ARGOS_STATUS_OK) {
    release_capture(capture);
    return direction_status;
  }
  if (pthread_create(&capture->worker, NULL, capture_worker, capture) != 0) {
    release_capture(capture); return ARGOS_STATUS_INTERNAL_ERROR;
  }
  *out_capture = capture;
  return ARGOS_STATUS_OK;
}

int32_t ARGOS_CALL argos_capture_open(const char* interface_name) {
  if (interface_name == NULL || interface_name[0] == '\0') return ARGOS_STATUS_INVALID_ARGUMENT;
  return if_nametoindex(interface_name) == 0 ? ARGOS_STATUS_INVALID_ARGUMENT : ARGOS_STATUS_OK;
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
  memset(out_stats, 0, struct_size >= sizeof(*out_stats) ? sizeof(*out_stats) : legacy_size);
  out_stats->struct_size = struct_size;
  out_stats->flags = capture->stats_flags;
  out_stats->packets_delivered = atomic_load_explicit(&capture->packets_delivered, memory_order_relaxed);
  out_stats->bytes_delivered = atomic_load_explicit(&capture->bytes_delivered, memory_order_relaxed);

  if (pthread_mutex_lock(&capture->stats_lock) != 0) return ARGOS_STATUS_INTERNAL_ERROR;
  struct tpacket_stats_v3 kernel_stats;
  memset(&kernel_stats, 0, sizeof(kernel_stats));
  socklen_t stats_length = sizeof(kernel_stats);
  if (getsockopt(capture->socket_fd, SOL_PACKET, PACKET_STATISTICS,
                 &kernel_stats, &stats_length) == 0) {
    capture->kernel_packets += kernel_stats.tp_packets;
    capture->kernel_drops += kernel_stats.tp_drops;
    capture->queue_freezes += kernel_stats.tp_freeze_q_cnt;
  } else {
    pthread_mutex_unlock(&capture->stats_lock);
    return ARGOS_STATUS_UNSUPPORTED;
  }
  out_stats->kernel_packets = capture->kernel_packets;
  out_stats->kernel_drops = capture->kernel_drops;
  out_stats->queue_freezes = capture->queue_freezes;
  if (struct_size >= sizeof(*out_stats))
    out_stats->malformed_blocks = __atomic_load_n(&capture->malformed_blocks, __ATOMIC_RELAXED);
  pthread_mutex_unlock(&capture->stats_lock);
  return ARGOS_STATUS_OK;
}

void ARGOS_CALL argos_capture_stop(argos_capture* capture) {
  if (capture == NULL) return;
  atomic_store_explicit(&capture->stop_requested, 1, memory_order_release);
  (void)pthread_join(capture->worker, NULL);
  release_capture(capture);
}
