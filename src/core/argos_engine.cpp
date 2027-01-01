#include "argos/argos_abi.h"
#include "argos_rust_ffi.h"
#include "argos_engine_internal.h"
#if defined(ARGOS_BUILD_TESTS)
#include "argos_engine_test.h"
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <mutex>

struct argos_engine {
  uint32_t max_flows;
  uint32_t flags;
  std::mutex lifecycle_mutex;
  uint32_t active_capture_count{0};
  bool destroy_requested{false};
  std::atomic<uint64_t> packets_processed{0};
  std::atomic<uint64_t> bytes_processed{0};
  std::atomic<uint64_t> packets_parsed{0};
  std::atomic<uint64_t> malformed_packets{0};
  std::atomic<uint64_t> truncated_packets{0};
  std::atomic<uint64_t> unsupported_packets{0};
  std::atomic<uint64_t> tcp_packets{0};
  std::atomic<uint64_t> udp_packets{0};
  std::atomic<uint64_t> http1_requests{0};
  std::atomic<uint64_t> dns_questions{0};
  std::atomic<uint64_t> tls_sni{0};
  std::atomic<uint64_t> l7_incomplete{0};
  std::atomic<uint64_t> l7_errors{0};
};

namespace {
constexpr uint16_t kEtherTypeIpv4 = 0x0800;
constexpr uint16_t kEtherTypeIpv6 = 0x86DD;
constexpr uint16_t kEtherTypeVlan = 0x8100;
constexpr uint16_t kEtherTypeQinQ = 0x88A8;
constexpr uint16_t kEtherTypeVlan9100 = 0x9100;
constexpr uint32_t kMaxIpv6ExtensionHeaders = 8;
constexpr uint32_t kMaxIpv6ExtensionBytes = 2048;

uint16_t read_be16(const uint8_t* p) noexcept {
  return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

bool has_bytes(uint32_t length, uint32_t offset, uint32_t needed) noexcept {
  return offset <= length && needed <= length - offset;
}

bool is_vlan(uint16_t ether_type) noexcept {
  return ether_type == kEtherTypeVlan || ether_type == kEtherTypeQinQ ||
         ether_type == kEtherTypeVlan9100;
}

int32_t decode_packet(const uint8_t* packet, uint32_t captured_length,
                      uint32_t wire_length, argos_packet_info* out) noexcept {
  if (captured_length < 14) return ARGOS_STATUS_TRUNCATED;

  out->captured_length = captured_length;
  out->wire_length = wire_length == 0 ? captured_length : wire_length;

  uint32_t offset = 14;
  uint16_t ether_type = read_be16(packet + 12);
  while (is_vlan(ether_type)) {
    if (out->vlan_count >= 2) return ARGOS_STATUS_LIMIT_EXCEEDED;
    if (!has_bytes(captured_length, offset, 4)) return ARGOS_STATUS_TRUNCATED;
    ether_type = read_be16(packet + offset + 2);
    offset += 4;
    ++out->vlan_count;
  }
  out->ether_type = ether_type;

  uint32_t ip_end = captured_length;
  uint8_t protocol = 0;
  uint32_t transport_offset = 0;

  if (ether_type == kEtherTypeIpv4) {
    if (!has_bytes(captured_length, offset, 20)) return ARGOS_STATUS_TRUNCATED;
    const uint8_t version_ihl = packet[offset];
    if ((version_ihl >> 4) != 4) return ARGOS_STATUS_MALFORMED_PACKET;
    const uint32_t header_length = static_cast<uint32_t>(version_ihl & 0x0Fu) * 4u;
    if (header_length < 20) return ARGOS_STATUS_MALFORMED_PACKET;
    if (!has_bytes(captured_length, offset, header_length)) return ARGOS_STATUS_TRUNCATED;
    const uint16_t total_length = read_be16(packet + offset + 2);
    if (total_length < header_length) return ARGOS_STATUS_MALFORMED_PACKET;
    if (!has_bytes(captured_length, offset, total_length)) return ARGOS_STATUS_TRUNCATED;
    ip_end = offset + total_length;
    out->ip_version = 4;
    std::memcpy(out->source_address + 12, packet + offset + 12, 4);
    std::memcpy(out->destination_address + 12, packet + offset + 16, 4);
    protocol = packet[offset + 9];
    const uint16_t fragment = read_be16(packet + offset + 6);
    const uint16_t fragment_offset = static_cast<uint16_t>(fragment & 0x1FFFu);
    const bool more_fragments = (fragment & 0x2000u) != 0;
    if (fragment_offset != 0 || more_fragments) out->flags |= ARGOS_PACKET_FLAG_FRAGMENTED;
    if (more_fragments) out->flags |= ARGOS_PACKET_FLAG_MORE_FRAGMENTS;
    transport_offset = offset + header_length;
    if (fragment_offset != 0) {
      out->transport_protocol = protocol;
      out->payload_offset = transport_offset;
      out->payload_length = ip_end - transport_offset;
      return ARGOS_STATUS_OK;
    }
  } else if (ether_type == kEtherTypeIpv6) {
    if (!has_bytes(captured_length, offset, 40)) return ARGOS_STATUS_TRUNCATED;
    if ((packet[offset] >> 4) != 6) return ARGOS_STATUS_MALFORMED_PACKET;
    const uint16_t payload_length = read_be16(packet + offset + 4);
    if (payload_length == 0) return ARGOS_STATUS_UNSUPPORTED; // IPv6 jumbograms are not implemented.
    if (!has_bytes(captured_length, offset + 40, payload_length)) return ARGOS_STATUS_TRUNCATED;
    ip_end = offset + 40 + payload_length;
    out->ip_version = 6;
    std::memcpy(out->source_address, packet + offset + 8, 16);
    std::memcpy(out->destination_address, packet + offset + 24, 16);
    protocol = packet[offset + 6];
    transport_offset = offset + 40;

    uint32_t extension_bytes = 0;
    uint32_t extension_count = 0;
    while (protocol == 0 || protocol == 43 || protocol == 44 || protocol == 51 ||
           protocol == 60 || protocol == 135) {
      if (++extension_count > kMaxIpv6ExtensionHeaders ||
          extension_bytes >= kMaxIpv6ExtensionBytes) return ARGOS_STATUS_LIMIT_EXCEEDED;
      if (protocol == 44) {
        if (!has_bytes(ip_end, transport_offset, 8)) return ARGOS_STATUS_TRUNCATED;
        const uint8_t next = packet[transport_offset];
        const uint16_t fragment = read_be16(packet + transport_offset + 2);
        const uint16_t fragment_offset = static_cast<uint16_t>((fragment & 0xFFF8u) >> 3);
        const bool more_fragments = (fragment & 1u) != 0;
        out->flags |= ARGOS_PACKET_FLAG_FRAGMENTED;
        if (more_fragments) out->flags |= ARGOS_PACKET_FLAG_MORE_FRAGMENTS;
        transport_offset += 8;
        extension_bytes += 8;
        protocol = next;
        out->flags |= ARGOS_PACKET_FLAG_IPV6_EXTENSIONS;
        if (fragment_offset != 0) {
          out->transport_protocol = protocol;
          out->payload_offset = transport_offset;
          out->payload_length = ip_end - transport_offset;
          return ARGOS_STATUS_OK;
        }
        continue;
      }
      if (!has_bytes(ip_end, transport_offset, 2)) return ARGOS_STATUS_TRUNCATED;
      const uint8_t next = packet[transport_offset];
      const uint32_t header_length = protocol == 51
          ? (static_cast<uint32_t>(packet[transport_offset + 1]) + 2u) * 4u
          : (static_cast<uint32_t>(packet[transport_offset + 1]) + 1u) * 8u;
      if (header_length < 8 || !has_bytes(ip_end, transport_offset, header_length))
        return ARGOS_STATUS_TRUNCATED;
      if (header_length > kMaxIpv6ExtensionBytes - extension_bytes)
        return ARGOS_STATUS_LIMIT_EXCEEDED;
      transport_offset += header_length;
      extension_bytes += header_length;
      protocol = next;
      out->flags |= ARGOS_PACKET_FLAG_IPV6_EXTENSIONS;
    }
  } else {
    return ARGOS_STATUS_UNSUPPORTED;
  }

  out->transport_protocol = protocol;
  if (protocol == ARGOS_TRANSPORT_TCP) {
    if (!has_bytes(ip_end, transport_offset, 20)) return ARGOS_STATUS_TRUNCATED;
    const uint32_t tcp_header_length =
        static_cast<uint32_t>(packet[transport_offset + 12] >> 4) * 4u;
    if (tcp_header_length < 20) return ARGOS_STATUS_MALFORMED_PACKET;
    if (!has_bytes(ip_end, transport_offset, tcp_header_length)) return ARGOS_STATUS_TRUNCATED;
    out->source_port = read_be16(packet + transport_offset);
    out->destination_port = read_be16(packet + transport_offset + 2);
    out->payload_offset = transport_offset + tcp_header_length;
    out->payload_length = ip_end - out->payload_offset;
    out->flags |= ARGOS_PACKET_FLAG_TCP;
  } else if (protocol == ARGOS_TRANSPORT_UDP) {
    if (!has_bytes(ip_end, transport_offset, 8)) return ARGOS_STATUS_TRUNCATED;
    const uint16_t udp_length = read_be16(packet + transport_offset + 4);
    if (udp_length < 8 || !has_bytes(ip_end, transport_offset, udp_length))
      return ARGOS_STATUS_MALFORMED_PACKET;
    out->source_port = read_be16(packet + transport_offset);
    out->destination_port = read_be16(packet + transport_offset + 2);
    out->payload_offset = transport_offset + 8;
    out->payload_length = static_cast<uint32_t>(udp_length) - 8u;
    out->flags |= ARGOS_PACKET_FLAG_UDP;
  } else {
    out->payload_offset = transport_offset;
    out->payload_length = ip_end - transport_offset;
  }
  return ARGOS_STATUS_OK;
}
} // namespace

extern "C" uint32_t ARGOS_CALL argos_abi_version(void) { return ARGOS_ABI_VERSION; }

extern "C" int32_t ARGOS_CALL argos_engine_create(const argos_engine_config* config,
                                                   argos_engine** out_engine) {
  if (out_engine == nullptr) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_engine = nullptr;
  if (config == nullptr || config->struct_size < sizeof(argos_engine_config))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  if (config->abi_version != ARGOS_ABI_VERSION) return ARGOS_STATUS_UNSUPPORTED;
  const uint32_t max_flows = std::clamp(config->max_flows, 1u, 1'000'000u);
  auto* engine = new (std::nothrow) argos_engine{};
  if (engine == nullptr) return ARGOS_STATUS_INTERNAL_ERROR;
  engine->max_flows = max_flows;
  engine->flags = config->flags;
  *out_engine = engine;
  return ARGOS_STATUS_OK;
}

extern "C" int32_t ARGOS_CALL argos_engine_capture_acquire_internal(argos_engine* engine) {
  if (engine == nullptr) return ARGOS_STATUS_INVALID_ARGUMENT;
  std::lock_guard<std::mutex> lock(engine->lifecycle_mutex);
  if (engine->destroy_requested) return ARGOS_STATUS_INVALID_ARGUMENT;
  if (engine->active_capture_count == UINT32_MAX) return ARGOS_STATUS_LIMIT_EXCEEDED;
  ++engine->active_capture_count;
  return ARGOS_STATUS_OK;
}

extern "C" int32_t ARGOS_CALL argos_engine_capture_release_internal(argos_engine* engine) {
  if (engine == nullptr) return ARGOS_STATUS_INVALID_ARGUMENT;
  std::lock_guard<std::mutex> lock(engine->lifecycle_mutex);
  if (engine->active_capture_count == 0) return ARGOS_STATUS_INVALID_ARGUMENT;
  --engine->active_capture_count;
  return ARGOS_STATUS_OK;
}

extern "C" int32_t ARGOS_CALL argos_engine_try_destroy(argos_engine* engine) {
  if (engine == nullptr) return ARGOS_STATUS_INVALID_ARGUMENT;
  {
    std::lock_guard<std::mutex> lock(engine->lifecycle_mutex);
    if (engine->active_capture_count != 0) return ARGOS_STATUS_BUSY;
    engine->destroy_requested = true;
  }
  delete engine;
  return ARGOS_STATUS_OK;
}

extern "C" void ARGOS_CALL argos_engine_destroy(argos_engine* engine) {
  /* Preserve the legacy ABI while refusing to free an engine still used by capture. */
  (void)argos_engine_try_destroy(engine);
}

#if defined(ARGOS_BUILD_TESTS)
extern "C" ARGOS_API int32_t ARGOS_CALL argos_engine_test_acquire_capture(argos_engine* engine) {
  return argos_engine_capture_acquire_internal(engine);
}
extern "C" ARGOS_API int32_t ARGOS_CALL argos_engine_test_release_capture(argos_engine* engine) {
  return argos_engine_capture_release_internal(engine);
}
#endif

extern "C" int32_t ARGOS_CALL argos_engine_get_info(argos_engine* engine,
                                                      argos_engine_info* out_info) {
  if (engine == nullptr || out_info == nullptr ||
      out_info->struct_size < sizeof(argos_engine_info)) return ARGOS_STATUS_INVALID_ARGUMENT;
  out_info->abi_version = ARGOS_ABI_VERSION;
  std::snprintf(out_info->version, sizeof(out_info->version), "%s", "2.0.0");
  std::snprintf(out_info->build_id, sizeof(out_info->build_id), "%s", "source-build");
  return ARGOS_STATUS_OK;
}

extern "C" int32_t ARGOS_CALL argos_engine_get_stats(
    argos_engine* engine, argos_engine_stats* out_stats) {
  if (engine == nullptr || out_stats == nullptr ||
      out_stats->struct_size < sizeof(argos_engine_stats))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  const uint32_t struct_size = out_stats->struct_size;
  std::memset(out_stats, 0, sizeof(*out_stats));
  out_stats->struct_size = struct_size;
  out_stats->packets_processed = engine->packets_processed.load(std::memory_order_relaxed);
  out_stats->bytes_processed = engine->bytes_processed.load(std::memory_order_relaxed);
  out_stats->packets_parsed = engine->packets_parsed.load(std::memory_order_relaxed);
  out_stats->malformed_packets = engine->malformed_packets.load(std::memory_order_relaxed);
  out_stats->truncated_packets = engine->truncated_packets.load(std::memory_order_relaxed);
  out_stats->unsupported_packets = engine->unsupported_packets.load(std::memory_order_relaxed);
  out_stats->tcp_packets = engine->tcp_packets.load(std::memory_order_relaxed);
  out_stats->udp_packets = engine->udp_packets.load(std::memory_order_relaxed);
  out_stats->http1_requests = engine->http1_requests.load(std::memory_order_relaxed);
  out_stats->dns_questions = engine->dns_questions.load(std::memory_order_relaxed);
  out_stats->tls_sni = engine->tls_sni.load(std::memory_order_relaxed);
  out_stats->l7_incomplete = engine->l7_incomplete.load(std::memory_order_relaxed);
  out_stats->l7_errors = engine->l7_errors.load(std::memory_order_relaxed);
  return ARGOS_STATUS_OK;
}

extern "C" int32_t ARGOS_CALL argos_engine_process_packet(
    argos_engine* engine, const uint8_t* packet, uint32_t captured_length,
    uint32_t wire_length, argos_packet_info* out_info) {
  if (engine == nullptr || packet == nullptr || out_info == nullptr ||
      out_info->struct_size < sizeof(argos_packet_info) ||
      (wire_length != 0 && wire_length < captured_length))
    return ARGOS_STATUS_INVALID_ARGUMENT;
  const uint32_t struct_size = out_info->struct_size;
  std::memset(out_info, 0, sizeof(*out_info));
  out_info->struct_size = struct_size;
  engine->packets_processed.fetch_add(1, std::memory_order_relaxed);
  engine->bytes_processed.fetch_add(captured_length, std::memory_order_relaxed);
  const int32_t status = decode_packet(packet, captured_length, wire_length, out_info);
  if (status == ARGOS_STATUS_OK) {
    engine->packets_parsed.fetch_add(1, std::memory_order_relaxed);
    if ((out_info->flags & ARGOS_PACKET_FLAG_TCP) != 0)
      engine->tcp_packets.fetch_add(1, std::memory_order_relaxed);
    if ((out_info->flags & ARGOS_PACKET_FLAG_UDP) != 0)
      engine->udp_packets.fetch_add(1, std::memory_order_relaxed);

    if (out_info->payload_length != 0 &&
        out_info->payload_offset <= captured_length &&
        out_info->payload_length <= captured_length - out_info->payload_offset) {
      const uint8_t* payload = packet + out_info->payload_offset;
      argos_rust_parse_result parsed{};
      parsed.struct_size = sizeof(parsed);
      int32_t l7_status = ARGOS_RUST_STATUS_NO_MATCH;
      if ((out_info->flags & ARGOS_PACKET_FLAG_TCP) != 0 && out_info->destination_port == 80) {
        l7_status = argos_rust_parse_http1(payload, out_info->payload_length, 16384, 128, &parsed);
        if (l7_status == ARGOS_RUST_STATUS_OK)
          engine->http1_requests.fetch_add(1, std::memory_order_relaxed);
      } else if ((out_info->flags & ARGOS_PACKET_FLAG_UDP) != 0 &&
                 (out_info->source_port == 53 || out_info->destination_port == 53)) {
        l7_status = argos_rust_parse_dns(payload, out_info->payload_length, &parsed);
        if (l7_status == ARGOS_RUST_STATUS_OK)
          engine->dns_questions.fetch_add(1, std::memory_order_relaxed);
      } else if ((out_info->flags & ARGOS_PACKET_FLAG_TCP) != 0 && out_info->destination_port == 443) {
        l7_status = argos_rust_parse_tls_client_hello(payload, out_info->payload_length, &parsed);
        if (l7_status == ARGOS_RUST_STATUS_OK)
          engine->tls_sni.fetch_add(1, std::memory_order_relaxed);
      }
      if (l7_status == ARGOS_RUST_STATUS_INCOMPLETE)
        engine->l7_incomplete.fetch_add(1, std::memory_order_relaxed);
      else if (l7_status == ARGOS_RUST_STATUS_MALFORMED ||
               l7_status == ARGOS_RUST_STATUS_TOO_LARGE ||
               l7_status == ARGOS_RUST_STATUS_AMBIGUOUS)
        engine->l7_errors.fetch_add(1, std::memory_order_relaxed);
    }
  } else if (status == ARGOS_STATUS_MALFORMED_PACKET) {
    engine->malformed_packets.fetch_add(1, std::memory_order_relaxed);
  } else if (status == ARGOS_STATUS_TRUNCATED) {
    engine->truncated_packets.fetch_add(1, std::memory_order_relaxed);
  } else if (status == ARGOS_STATUS_UNSUPPORTED || status == ARGOS_STATUS_LIMIT_EXCEEDED) {
    engine->unsupported_packets.fetch_add(1, std::memory_order_relaxed);
  }
  return status;
}
