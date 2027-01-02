#include "argos/argos_abi.h"
#include "argos_engine_test.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <vector>

namespace {
#define CHECK(expression) do { if (!(expression)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expression); std::exit(EXIT_FAILURE); } } while (false)
bool test_ipv4_tcp(argos_engine* engine) {
  std::array<uint8_t, 58> frame{};
  frame[12] = 0x08; frame[13] = 0x00; // Ethernet IPv4
  frame[14] = 0x45; frame[16] = 0x00; frame[17] = 0x2C; // IPv4, 44 bytes
  frame[22] = 64; frame[23] = ARGOS_TRANSPORT_TCP;
  frame[26] = 192; frame[27] = 0; frame[28] = 2; frame[29] = 1;
  frame[30] = 198; frame[31] = 51; frame[32] = 100; frame[33] = 2;
  frame[34] = 0xC3; frame[35] = 0x50; // 50000
  frame[36] = 0x00; frame[37] = 0x50; // 80
  frame[46] = 0x50; // TCP header length 20
  frame[54] = 't'; frame[55] = 'e'; frame[56] = 's'; frame[57] = 't';

  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(), frame.size(), &info) == ARGOS_STATUS_OK);
  CHECK(info.ip_version == 4 && info.transport_protocol == ARGOS_TRANSPORT_TCP);
  CHECK(info.source_port == 50000 && info.destination_port == 80);
  CHECK(info.payload_offset == 54 && info.payload_length == 4);
  CHECK((info.flags & ARGOS_PACKET_FLAG_TCP) != 0);
  CHECK(info.source_address[12] == 192 && info.source_address[15] == 1);
  return true;
}

bool test_ipv6_udp(argos_engine* engine) {
  std::array<uint8_t, 65> frame{};
  frame[12] = 0x86; frame[13] = 0xDD;
  frame[14] = 0x60; frame[18] = 0; frame[19] = 11; // IPv6 payload length
  frame[20] = ARGOS_TRANSPORT_UDP; frame[21] = 64;
  frame[22] = 0x20; frame[23] = 0x01; frame[37] = 1;
  frame[38] = 0x20; frame[39] = 0x01; frame[53] = 2;
  frame[54] = 0x14; frame[55] = 0xE9; // 5353
  frame[56] = 0x00; frame[57] = 0x35; // 53
  frame[58] = 0; frame[59] = 11;
  frame[62] = 'd'; frame[63] = 'n'; frame[64] = 's';

  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(), 0, &info) == ARGOS_STATUS_OK);
  CHECK(info.ip_version == 6 && info.transport_protocol == ARGOS_TRANSPORT_UDP);
  CHECK(info.source_port == 5353 && info.destination_port == 53);
  CHECK(info.payload_offset == 62 && info.payload_length == 3);
  return true;
}


bool test_non_initial_fragment_protocol(argos_engine* engine) {
  // IPv4: a non-initial fragment still carries the original IP protocol number.
  std::array<uint8_t, 42> ipv4{};
  ipv4[12] = 0x08; ipv4[13] = 0x00;
  ipv4[14] = 0x45;
  ipv4[16] = 0x00; ipv4[17] = 0x1C; // IPv4 total length: 28 bytes
  ipv4[20] = 0x00; ipv4[21] = 0x01; // Fragment offset: one 8-byte unit
  ipv4[22] = 64; ipv4[23] = ARGOS_TRANSPORT_TCP;
  argos_packet_info ipv4_info{}; ipv4_info.struct_size = sizeof(ipv4_info);
  CHECK(argos_engine_process_packet(engine, ipv4.data(), ipv4.size(),
                                    static_cast<uint32_t>(ipv4.size()), &ipv4_info) == ARGOS_STATUS_OK);
  CHECK(ipv4_info.ip_version == 4);
  CHECK(ipv4_info.transport_protocol == ARGOS_TRANSPORT_TCP);
  CHECK((ipv4_info.flags & ARGOS_PACKET_FLAG_FRAGMENTED) != 0);

  // IPv6: the Fragment extension's Next Header identifies the original protocol.
  std::array<uint8_t, 70> ipv6{};
  ipv6[12] = 0x86; ipv6[13] = 0xDD;
  ipv6[14] = 0x60;
  ipv6[18] = 0x00; ipv6[19] = 0x10; // IPv6 payload: Fragment header + 8 bytes
  ipv6[20] = 44; ipv6[21] = 64; // Next Header: Fragment
  ipv6[54] = ARGOS_TRANSPORT_TCP; // Fragment header's Next Header
  ipv6[56] = 0x00; ipv6[57] = 0x08; // Non-zero fragment offset
  argos_packet_info ipv6_info{}; ipv6_info.struct_size = sizeof(ipv6_info);
  CHECK(argos_engine_process_packet(engine, ipv6.data(), ipv6.size(),
                                    static_cast<uint32_t>(ipv6.size()), &ipv6_info) == ARGOS_STATUS_OK);
  CHECK(ipv6_info.ip_version == 6);
  CHECK(ipv6_info.transport_protocol == ARGOS_TRANSPORT_TCP);
  CHECK((ipv6_info.flags & ARGOS_PACKET_FLAG_FRAGMENTED) != 0);
  return true;
}

bool test_vlan_and_truncation(argos_engine* engine) {
  std::array<uint8_t, 18> vlan{};
  vlan[12] = 0x81; vlan[13] = 0x00;
  vlan[16] = 0x08; vlan[17] = 0x00;
  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, vlan.data(), vlan.size(), 0, &info) == ARGOS_STATUS_TRUNCATED);
  CHECK(info.vlan_count == 1);
  CHECK(argos_engine_process_packet(engine, vlan.data(), 10, 0, &info) == ARGOS_STATUS_TRUNCATED);
  return true;
}

bool test_rejects_malformed_and_bad_abi_sizes(argos_engine* engine) {
  std::array<uint8_t, 58> frame{};
  frame[12] = 0x08; frame[13] = 0x00;
  frame[14] = 0x44; // IPv4 with invalid IHL (16 bytes)
  frame[16] = 0x00; frame[17] = 0x2C;
  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(), 0, &info) == ARGOS_STATUS_MALFORMED_PACKET);
  info.struct_size = sizeof(info) - 1;
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(), 0, &info) == ARGOS_STATUS_INVALID_ARGUMENT);
  info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(), frame.size() - 1, &info) == ARGOS_STATUS_INVALID_ARGUMENT);
  return true;
}


bool test_vlan_depth_limit(argos_engine* engine) {
  std::array<uint8_t, 26> frame{};
  frame[12] = 0x81; frame[13] = 0x00;
  frame[16] = 0x81; frame[17] = 0x00;
  frame[20] = 0x81; frame[21] = 0x00;
  frame[24] = 0x08; frame[25] = 0x00;
  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), frame.size(),
                                    frame.size(), &info) == ARGOS_STATUS_LIMIT_EXCEEDED);
  CHECK(info.vlan_count == 2);
  return true;
}

bool test_ipv6_extension_chain_limit(argos_engine* engine) {
  constexpr std::size_t extension_count = 9;
  constexpr std::size_t payload_length = extension_count * 8 + 8;
  std::vector<uint8_t> frame(14 + 40 + payload_length, 0);
  frame[12] = 0x86; frame[13] = 0xDD;
  frame[14] = 0x60;
  frame[18] = static_cast<uint8_t>(payload_length >> 8);
  frame[19] = static_cast<uint8_t>(payload_length);
  frame[20] = 0; // Hop-by-Hop extension chain.
  frame[21] = 64;
  for (std::size_t i = 0; i < extension_count; ++i) {
    const std::size_t offset = 54 + i * 8;
    frame[offset] = (i + 1 == extension_count) ? ARGOS_TRANSPORT_UDP : 0;
    frame[offset + 1] = 0; // Eight-byte extension header.
  }
  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(),
                                    static_cast<uint32_t>(frame.size()),
                                    static_cast<uint32_t>(frame.size()), &info) ==
        ARGOS_STATUS_LIMIT_EXCEEDED);
  return true;
}

bool test_engine_null_handle() {
  std::array<uint8_t, 14> frame{};
  frame[12] = 0x08; frame[13] = 0x00;
  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(nullptr, frame.data(),
                                    static_cast<uint32_t>(frame.size()),
                                    static_cast<uint32_t>(frame.size()), &info) ==
        ARGOS_STATUS_INVALID_ARGUMENT);
  argos_engine_stats stats{}; stats.struct_size = sizeof(stats);
  CHECK(argos_engine_get_stats(nullptr, &stats) == ARGOS_STATUS_INVALID_ARGUMENT);
  return true;
}

bool test_rust_http_integration(argos_engine* engine) {
  constexpr std::string_view request = "GET /argos HTTP/1.1\r\nHost: example.test\r\n\r\n";
  std::vector<uint8_t> frame(14 + 20 + 20 + request.size(), 0);
  frame[12] = 0x08; frame[13] = 0x00;
  frame[14] = 0x45;
  const uint16_t ip_length = static_cast<uint16_t>(20 + 20 + request.size());
  frame[16] = static_cast<uint8_t>(ip_length >> 8); frame[17] = static_cast<uint8_t>(ip_length);
  frame[22] = 64; frame[23] = ARGOS_TRANSPORT_TCP;
  frame[26] = 192; frame[29] = 10; frame[30] = 198; frame[33] = 20;
  frame[34] = 0xC3; frame[35] = 0x50;
  frame[36] = 0x00; frame[37] = 0x50;
  frame[46] = 0x50;
  std::memcpy(frame.data() + 54, request.data(), request.size());

  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), static_cast<uint32_t>(frame.size()),
                                    static_cast<uint32_t>(frame.size()), &info) == ARGOS_STATUS_OK);
  CHECK(info.destination_port == 80 && info.payload_length == request.size());
  return true;
}

bool test_rust_dns_integration(argos_engine* engine) {
  const std::array<uint8_t, 21> dns = {
      0x12,0x34,0x01,0x00,0x00,0x01,0,0,0,0,0,0,
      3,'d','n','s',0,0,1,0,1
  };
  std::vector<uint8_t> frame(14 + 20 + 8 + dns.size(), 0);
  frame[12] = 0x08; frame[13] = 0x00;
  frame[14] = 0x45;
  const uint16_t ip_length = static_cast<uint16_t>(20 + 8 + dns.size());
  frame[16] = static_cast<uint8_t>(ip_length >> 8); frame[17] = static_cast<uint8_t>(ip_length);
  frame[22] = 64; frame[23] = ARGOS_TRANSPORT_UDP;
  frame[26] = 192; frame[29] = 10; frame[30] = 198; frame[33] = 20;
  frame[34] = 0xCF; frame[35] = 0x08; // 53000
  frame[36] = 0x00; frame[37] = 0x35; // DNS 53
  const uint16_t udp_length = static_cast<uint16_t>(8 + dns.size());
  frame[38] = static_cast<uint8_t>(udp_length >> 8); frame[39] = static_cast<uint8_t>(udp_length);
  std::memcpy(frame.data() + 42, dns.data(), dns.size());

  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), static_cast<uint32_t>(frame.size()),
                                    static_cast<uint32_t>(frame.size()), &info) == ARGOS_STATUS_OK);
  CHECK(info.destination_port == 53 && info.payload_length == dns.size());
  return true;
}

bool test_rust_tls_integration(argos_engine* engine) {
  std::vector<uint8_t> tls = {22,3,1,0,63, 1,0,0,59, 3,3};
  tls.insert(tls.end(), 32, 0); // ClientHello random
  const std::array<uint8_t, 25> rest = {
      0, 0,2,0x13,0x01, 1,0, 0,16,
      0,0,0,12, 0,10, 0,0,7, 'e','x','a','m','p','l','e'
  };
  tls.insert(tls.end(), rest.begin(), rest.end());
  CHECK(tls.size() == 68);

  std::vector<uint8_t> frame(14 + 20 + 20 + tls.size(), 0);
  frame[12] = 0x08; frame[13] = 0x00;
  frame[14] = 0x45;
  const uint16_t ip_length = static_cast<uint16_t>(20 + 20 + tls.size());
  frame[16] = static_cast<uint8_t>(ip_length >> 8); frame[17] = static_cast<uint8_t>(ip_length);
  frame[22] = 64; frame[23] = ARGOS_TRANSPORT_TCP;
  frame[26] = 192; frame[29] = 10; frame[30] = 198; frame[33] = 20;
  frame[34] = 0xC3; frame[35] = 0x50;
  frame[36] = 0x01; frame[37] = 0xBB; // TLS 443
  frame[46] = 0x50;
  std::memcpy(frame.data() + 54, tls.data(), tls.size());

  argos_packet_info info{}; info.struct_size = sizeof(info);
  CHECK(argos_engine_process_packet(engine, frame.data(), static_cast<uint32_t>(frame.size()),
                                    static_cast<uint32_t>(frame.size()), &info) == ARGOS_STATUS_OK);
  CHECK(info.destination_port == 443 && info.payload_length == tls.size());
  return true;
}
} // namespace

int main() {
  CHECK(argos_abi_version() == ARGOS_ABI_VERSION);
  argos_engine_config config{sizeof(argos_engine_config), ARGOS_ABI_VERSION, 4096, 0};
  auto undersized_config = config;
  undersized_config.struct_size = sizeof(undersized_config) - 1;
  argos_engine* undersized_engine = nullptr;
  CHECK(argos_engine_create(&undersized_config, &undersized_engine) ==
        ARGOS_STATUS_INVALID_ARGUMENT && undersized_engine == nullptr);
  CHECK(test_engine_null_handle());

  argos_engine* engine = nullptr;
  CHECK(argos_engine_create(&config, &engine) == ARGOS_STATUS_OK && engine != nullptr);

  argos_engine_info engine_info{}; engine_info.struct_size = sizeof(engine_info);
  CHECK(argos_engine_get_info(engine, &engine_info) == ARGOS_STATUS_OK);
  CHECK(engine_info.abi_version == ARGOS_ABI_VERSION &&
         std::strcmp(engine_info.version, "2.0.0") == 0);

  CHECK(test_ipv4_tcp(engine));
  CHECK(test_ipv6_udp(engine));
  CHECK(test_non_initial_fragment_protocol(engine));
  CHECK(test_vlan_and_truncation(engine));
  CHECK(test_rejects_malformed_and_bad_abi_sizes(engine));
  CHECK(test_rust_http_integration(engine));
  CHECK(test_rust_dns_integration(engine));
  CHECK(test_rust_tls_integration(engine));

  argos_engine_stats stats{}; stats.struct_size = sizeof(stats);
  CHECK(argos_engine_get_stats(engine, &stats) == ARGOS_STATUS_OK);
  CHECK(stats.packets_processed == 10 && stats.packets_parsed == 7);
  CHECK(stats.malformed_packets == 1 && stats.truncated_packets == 2);
  CHECK(stats.tcp_packets == 3 && stats.udp_packets == 2);
  CHECK(stats.http1_requests == 1 && stats.dns_questions == 1);
  CHECK(stats.tls_sni == 1 && stats.l7_incomplete == 2 && stats.l7_errors == 0);
  CHECK(test_vlan_depth_limit(engine));
  CHECK(test_ipv6_extension_chain_limit(engine));

  config.abi_version = 0;
  argos_engine* rejected = nullptr;
  CHECK(argos_engine_create(&config, &rejected) == ARGOS_STATUS_UNSUPPORTED && rejected == nullptr);
  CHECK(argos_capture_open(nullptr) == ARGOS_STATUS_INVALID_ARGUMENT);
  argos_capture* capture = nullptr;
  CHECK(argos_capture_start(nullptr, nullptr, nullptr, nullptr, &capture) == ARGOS_STATUS_INVALID_ARGUMENT);
  CHECK(capture == nullptr);

  /* Simulate two engine-backed capture references without requiring CAP_NET_RAW. */
  CHECK(argos_engine_test_acquire_capture(engine) == ARGOS_STATUS_OK);
  CHECK(argos_engine_test_acquire_capture(engine) == ARGOS_STATUS_OK);
  CHECK(argos_engine_try_destroy(engine) == ARGOS_STATUS_BUSY);

  /* The legacy void API must refuse to free an engine that captures still use. */
  argos_engine_destroy(engine);
  CHECK(argos_engine_get_info(engine, &engine_info) == ARGOS_STATUS_OK);

  CHECK(argos_engine_test_release_capture(engine) == ARGOS_STATUS_OK);
  CHECK(argos_engine_try_destroy(engine) == ARGOS_STATUS_BUSY);
  CHECK(argos_engine_test_release_capture(engine) == ARGOS_STATUS_OK);
  CHECK(argos_engine_try_destroy(engine) == ARGOS_STATUS_OK);
  return 0;
}
