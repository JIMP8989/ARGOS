#include "argos_tpacket3_internal.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(expression) do { if (!(expression)) { \
  std::fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__, #expression); \
  std::exit(EXIT_FAILURE); \
} } while (false)

namespace {
struct Fixture {
  alignas(TPACKET_ALIGNMENT) std::array<uint8_t, 4096> bytes{};
  uint32_t packet_offset = TPACKET_ALIGN(sizeof(struct tpacket_block_desc));

  Fixture() {
    auto* block = reinterpret_cast<struct tpacket_block_desc*>(bytes.data());
    block->version = TPACKET_V3;
    block->hdr.bh1.block_status = TP_STATUS_USER;
    block->hdr.bh1.num_pkts = 1;
    block->hdr.bh1.offset_to_first_pkt = packet_offset;
    auto* packet = reinterpret_cast<struct tpacket3_hdr*>(bytes.data() + packet_offset);
    packet->tp_mac = TPACKET3_HDRLEN;
    packet->tp_snaplen = 14;
    packet->tp_len = 14;
    packet->tp_nsec = 1;
    block->hdr.bh1.blk_len = packet_offset + TPACKET3_HDRLEN + 14;
  }
};

void test_valid_block_and_packet() {
  Fixture fixture;
  uint32_t first = 0, count = 0, length = 0, data_offset = 0;
  const struct tpacket3_hdr* packet = nullptr;
  CHECK(argos_tpacket3_validate_block(fixture.bytes.data(),
      static_cast<uint32_t>(fixture.bytes.size()), &first, &count, &length));
  CHECK(first == fixture.packet_offset && count == 1);
  CHECK(argos_tpacket3_validate_packet(fixture.bytes.data(), length, first,
                                       &packet, &data_offset));
  CHECK(packet->tp_snaplen == 14);
  CHECK(data_offset == first + TPACKET3_HDRLEN);
  CHECK(argos_tpacket3_validate_all_packets(fixture.bytes.data(), length, first, count));
}

void test_rejects_bad_block_metadata() {
  Fixture fixture;
  auto* block = reinterpret_cast<struct tpacket_block_desc*>(fixture.bytes.data());
  uint32_t first = 0, count = 0, length = 0;

  block->version = TPACKET_V1;
  CHECK(!argos_tpacket3_validate_block(fixture.bytes.data(), 4096, &first, &count, &length));
  block->version = TPACKET_V3;

  block->hdr.bh1.blk_len = 4097;
  CHECK(!argos_tpacket3_validate_block(fixture.bytes.data(), 4096, &first, &count, &length));
  block->hdr.bh1.blk_len = fixture.packet_offset + TPACKET3_HDRLEN + 14;

  block->hdr.bh1.offset_to_first_pkt = fixture.packet_offset + 1;
  CHECK(!argos_tpacket3_validate_block(fixture.bytes.data(), 4096, &first, &count, &length));
  block->hdr.bh1.offset_to_first_pkt = fixture.packet_offset;

  block->hdr.bh1.num_pkts = 0xffffffffU;
  CHECK(!argos_tpacket3_validate_block(fixture.bytes.data(), 4096, &first, &count, &length));
}

void test_rejects_bad_packet_metadata() {
  Fixture fixture;
  uint32_t first = 0, count = 0, length = 0, data_offset = 0;
  const struct tpacket3_hdr* packet = nullptr;
  CHECK(argos_tpacket3_validate_block(fixture.bytes.data(), 4096, &first, &count, &length));
  auto* header = reinterpret_cast<struct tpacket3_hdr*>(fixture.bytes.data() + first);

  header->tp_mac = 1;
  CHECK(!argos_tpacket3_validate_packet(fixture.bytes.data(), length, first, &packet, &data_offset));
  CHECK(!argos_tpacket3_validate_all_packets(fixture.bytes.data(), length, first, count));
  header->tp_mac = TPACKET3_HDRLEN;

  header->tp_snaplen = 15;
  CHECK(!argos_tpacket3_validate_packet(fixture.bytes.data(), length, first, &packet, &data_offset));
  CHECK(!argos_tpacket3_validate_all_packets(fixture.bytes.data(), length, first, count));
  header->tp_snaplen = 14;

  header->tp_nsec = 1000000000U;
  CHECK(!argos_tpacket3_validate_packet(fixture.bytes.data(), length, first, &packet, &data_offset));
}

void test_rejects_bad_next_offset() {
  const uint32_t aligned_header = TPACKET_ALIGN(sizeof(struct tpacket3_hdr));
  CHECK(argos_tpacket3_validate_next(1024, 128, aligned_header));
  CHECK(!argos_tpacket3_validate_next(1024, 128, aligned_header + 1));
  CHECK(!argos_tpacket3_validate_next(1024, 1000, aligned_header));
  CHECK(!argos_tpacket3_validate_next(1024, 128, 0));
}

void test_capture_tpacket_malformed_block() {
  Fixture fixture;
  auto* block = reinterpret_cast<struct tpacket_block_desc*>(fixture.bytes.data());
  block->version = TPACKET_V1;
  uint32_t first = 0, count = 0, length = 0;
  CHECK(!argos_tpacket3_validate_block(fixture.bytes.data(), 4096,
                                       &first, &count, &length));
  uint64_t malformed_blocks = 0;
  CHECK(argos_tpacket3_reject_block(fixture.bytes.data(), &malformed_blocks) == 1);
  CHECK(malformed_blocks == 1);
  CHECK(block->hdr.bh1.block_status == TP_STATUS_KERNEL);
}

void test_capture_tpacket_offset_overflow() {
  Fixture fixture;
  auto* block = reinterpret_cast<struct tpacket_block_desc*>(fixture.bytes.data());
  auto* packet = reinterpret_cast<struct tpacket3_hdr*>(
      fixture.bytes.data() + fixture.packet_offset);
  packet->tp_mac = 0xffffffffU;
  uint32_t first = 0, count = 0, length = 0;
  CHECK(argos_tpacket3_validate_block(fixture.bytes.data(), 4096,
                                      &first, &count, &length));
  CHECK(!argos_tpacket3_validate_all_packets(fixture.bytes.data(), length,
                                              first, count));
  uint64_t malformed_blocks = 0;
  CHECK(argos_tpacket3_reject_block(fixture.bytes.data(), &malformed_blocks) == 1);
  CHECK(malformed_blocks == 1);
  CHECK(block->hdr.bh1.block_status == TP_STATUS_KERNEL);
}
} // namespace

int main() {
  test_valid_block_and_packet();
  test_rejects_bad_block_metadata();
  test_rejects_bad_packet_metadata();
  test_rejects_bad_next_offset();
  test_capture_tpacket_malformed_block();
  test_capture_tpacket_offset_overflow();
  return 0;
}
