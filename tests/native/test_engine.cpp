#include "argos/argos_abi.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
} // namespace

int main() {
  CHECK(argos_abi_version() == ARGOS_ABI_VERSION);
  argos_engine_config config{sizeof(argos_engine_config), ARGOS_ABI_VERSION, 4096, 0};
  argos_engine* engine = nullptr;
  CHECK(argos_engine_create(&config, &engine) == ARGOS_STATUS_OK && engine != nullptr);

  argos_engine_info engine_info{}; engine_info.struct_size = sizeof(engine_info);
  CHECK(argos_engine_get_info(engine, &engine_info) == ARGOS_STATUS_OK);
  CHECK(engine_info.abi_version == ARGOS_ABI_VERSION &&
         std::strcmp(engine_info.version, "2.0.0") == 0);

  CHECK(test_ipv4_tcp(engine));
  CHECK(test_ipv6_udp(engine));
  CHECK(test_vlan_and_truncation(engine));
  CHECK(test_rejects_malformed_and_bad_abi_sizes(engine));

  argos_engine_stats stats{}; stats.struct_size = sizeof(stats);
  CHECK(argos_engine_get_stats(engine, &stats) == ARGOS_STATUS_OK);
  CHECK(stats.packets_processed == 5 && stats.packets_parsed == 2);
  CHECK(stats.malformed_packets == 1 && stats.truncated_packets == 2);
  CHECK(stats.tcp_packets == 1 && stats.udp_packets == 1);

  config.abi_version = 0;
  argos_engine* rejected = nullptr;
  CHECK(argos_engine_create(&config, &rejected) == ARGOS_STATUS_UNSUPPORTED && rejected == nullptr);
  CHECK(argos_capture_open(nullptr) == ARGOS_STATUS_INVALID_ARGUMENT);
  argos_capture* capture = nullptr;
  CHECK(argos_capture_start(nullptr, nullptr, nullptr, nullptr, &capture) == ARGOS_STATUS_INVALID_ARGUMENT);
  CHECK(capture == nullptr);
  argos_engine_destroy(engine);
  return 0;
}
