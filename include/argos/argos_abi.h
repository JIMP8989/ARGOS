#ifndef ARGOS_ABI_H
#define ARGOS_ABI_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
  #if defined(ARGOS_ENGINE_BUILD)
    #define ARGOS_API __declspec(dllexport)
  #else
    #define ARGOS_API __declspec(dllimport)
  #endif
  #define ARGOS_CALL __cdecl
#else
  #define ARGOS_API __attribute__((visibility("default")))
  #define ARGOS_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define ARGOS_ABI_VERSION 0x00020000u

#define ARGOS_STATUS_OK 0
#define ARGOS_STATUS_INVALID_ARGUMENT 1
#define ARGOS_STATUS_UNSUPPORTED 2
#define ARGOS_STATUS_INTERNAL_ERROR 3
#define ARGOS_STATUS_MALFORMED_PACKET 4
#define ARGOS_STATUS_TRUNCATED 5
#define ARGOS_STATUS_LIMIT_EXCEEDED 6
#define ARGOS_STATUS_PERMISSION_DENIED 7
#define ARGOS_STATUS_BUSY 8

#define ARGOS_PACKET_FLAG_FRAGMENTED       0x00000001u
#define ARGOS_PACKET_FLAG_MORE_FRAGMENTS   0x00000002u
#define ARGOS_PACKET_FLAG_TCP              0x00000004u
#define ARGOS_PACKET_FLAG_UDP              0x00000008u
#define ARGOS_PACKET_FLAG_IPV6_EXTENSIONS  0x00000010u

#define ARGOS_LINK_ETHERNET 1u
#define ARGOS_TRANSPORT_TCP 6u
#define ARGOS_TRANSPORT_UDP 17u
#define ARGOS_CAPTURE_STATS_KERNEL_DROPS_UNAVAILABLE 0x00000001u
#define ARGOS_CAPTURE_STATS_OUTGOING_FILTER_UNAVAILABLE 0x00000002u
#define ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED ARGOS_CAPTURE_STATS_OUTGOING_FILTER_UNAVAILABLE

#define ARGOS_CAPTURE_FLAG_INCOMING 0x00000001u
#define ARGOS_CAPTURE_FLAG_OUTGOING 0x00000002u
#define ARGOS_CAPTURE_FLAG_BOTH (ARGOS_CAPTURE_FLAG_INCOMING | ARGOS_CAPTURE_FLAG_OUTGOING)
#define ARGOS_CAPTURE_FLAG_DIRECTION_MASK ARGOS_CAPTURE_FLAG_BOTH

typedef struct argos_engine argos_engine;
typedef struct argos_capture argos_capture;
typedef void (ARGOS_CALL *argos_packet_callback)(
    const uint8_t* packet, uint32_t captured_length, uint32_t wire_length,
    uint64_t timestamp_ns, void* user_data);

typedef struct argos_capture_config {
  uint32_t struct_size;
  uint32_t block_size;
  uint32_t block_count;
  uint32_t frame_size;
  uint32_t retire_timeout_ms;
  /* Optional: zero preserves legacy incoming-only behavior. */
  uint32_t capture_flags;
} argos_capture_config;

typedef struct argos_engine_config {
  uint32_t struct_size;
  uint32_t abi_version;
  uint32_t max_flows;
  uint32_t flags;
} argos_engine_config;

typedef struct argos_engine_info {
  uint32_t struct_size;
  uint32_t abi_version;
  char version[32];
  char build_id[64];
} argos_engine_info;

typedef struct argos_engine_stats {
  uint32_t struct_size;
  uint32_t reserved;
  uint64_t packets_processed;
  uint64_t bytes_processed;
  uint64_t packets_parsed;
  uint64_t malformed_packets;
  uint64_t truncated_packets;
  uint64_t unsupported_packets;
  uint64_t tcp_packets;
  uint64_t udp_packets;
  uint64_t http1_requests;
  uint64_t dns_questions;
  uint64_t tls_sni;
  uint64_t l7_incomplete;
  uint64_t l7_errors;
} argos_engine_stats;

typedef struct argos_capture_stats {
  uint32_t struct_size;
  uint32_t flags;
  uint64_t packets_delivered;
  uint64_t bytes_delivered;
  uint64_t kernel_packets;
  uint64_t kernel_drops;
  uint64_t queue_freezes;
  /* Optional appended field; legacy stats struct size remains supported. */
  uint64_t malformed_blocks;
} argos_capture_stats;

/* All offsets are relative to the beginning of the captured link-layer frame. */
typedef struct argos_packet_info {
  uint32_t struct_size;
  uint32_t flags;
  uint32_t captured_length;
  uint32_t wire_length;
  uint32_t payload_offset;
  uint32_t payload_length;
  uint16_t ether_type;
  uint16_t source_port;
  uint16_t destination_port;
  uint8_t ip_version;
  uint8_t transport_protocol;
  uint8_t vlan_count;
  uint8_t reserved;
  uint8_t source_address[16];
  uint8_t destination_address[16];
} argos_packet_info;

ARGOS_API uint32_t ARGOS_CALL argos_abi_version(void);
ARGOS_API int32_t ARGOS_CALL argos_engine_create(const argos_engine_config* config, argos_engine** out_engine);
/*
 * Capture lifetime contract: every argos_capture_start_engine() must be paired
 * with argos_capture_stop() before the engine is destroyed. Do not race engine
 * destruction with capture start or other engine API calls.
 * argos_engine_try_destroy() returns BUSY while an engine-backed capture lives.
 * The legacy void destroy function is a safe no-op while captures are active;
 * call it again after stopping them, or prefer try_destroy for observable status.
 */
ARGOS_API int32_t ARGOS_CALL argos_engine_try_destroy(argos_engine* engine);
ARGOS_API void ARGOS_CALL argos_engine_destroy(argos_engine* engine);
ARGOS_API int32_t ARGOS_CALL argos_engine_get_info(argos_engine* engine, argos_engine_info* out_info);
ARGOS_API int32_t ARGOS_CALL argos_engine_get_stats(argos_engine* engine, argos_engine_stats* out_stats);
/* Linux uses AF_PACKET/TPACKET_V3. Windows NDISAPI is opt-in; other builds may return UNSUPPORTED. */
ARGOS_API int32_t ARGOS_CALL argos_capture_open(const char* interface_name);
ARGOS_API int32_t ARGOS_CALL argos_capture_start(
    const char* interface_name, const argos_capture_config* config,
    argos_packet_callback callback, void* user_data, argos_capture** out_capture);
ARGOS_API int32_t ARGOS_CALL argos_capture_start_engine(
    const char* interface_name, const argos_capture_config* config,
    argos_engine* engine, argos_capture** out_capture);
ARGOS_API int32_t ARGOS_CALL argos_capture_get_stats(argos_capture* capture, argos_capture_stats* out_stats);
ARGOS_API void ARGOS_CALL argos_capture_stop(argos_capture* capture);
ARGOS_API int32_t ARGOS_CALL argos_engine_process_packet(
    argos_engine* engine,
    const uint8_t* packet,
    uint32_t captured_length,
    uint32_t wire_length,
    argos_packet_info* out_info);

#ifdef __cplusplus
}
#endif

#endif
