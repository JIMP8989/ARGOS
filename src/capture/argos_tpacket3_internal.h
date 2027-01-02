#ifndef ARGOS_TPACKET3_INTERNAL_H
#define ARGOS_TPACKET3_INTERNAL_H

#include <linux/if_packet.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Validate kernel-owned TPACKET_V3 metadata before following any offset.
 * These helpers are intentionally internal and operate only on one mapped
 * block; they do not claim that a physical capture backend was exercised.
 */
static inline int argos_tpacket3_validate_block(
    const void* memory, uint32_t block_size, uint32_t* first_packet_offset,
    uint32_t* packet_count, uint32_t* block_length) {
  if (memory == NULL || first_packet_offset == NULL ||
      packet_count == NULL || block_length == NULL ||
      block_size < sizeof(struct tpacket_block_desc)) return 0;

  const struct tpacket_block_desc* block =
      (const struct tpacket_block_desc*)memory;
  const struct tpacket_hdr_v1* header = &block->hdr.bh1;
  const uint32_t length = header->blk_len;
  const uint32_t count = header->num_pkts;
  const uint32_t first = header->offset_to_first_pkt;
  const uint32_t minimum = TPACKET_ALIGN(sizeof(struct tpacket_block_desc));

  if (block->version != TPACKET_V3 ||
      length < sizeof(struct tpacket_block_desc) || length > block_size)
    return 0;
  if (count == 0) {
    if (first != 0 && (first < minimum || first > length)) return 0;
  } else {
    if (first < minimum || first >= length ||
        first % TPACKET_ALIGNMENT != 0) return 0;
    if (count > (length - first) / sizeof(struct tpacket3_hdr)) return 0;
  }

  *first_packet_offset = first;
  *packet_count = count;
  *block_length = length;
  return 1;
}

static inline int argos_tpacket3_validate_packet(
    const uint8_t* block, uint32_t block_length, uint32_t header_offset,
    const struct tpacket3_hdr** packet_header, uint32_t* packet_data_offset) {
  if (block == NULL || packet_header == NULL || packet_data_offset == NULL)
    return 0;
  if (header_offset % TPACKET_ALIGNMENT != 0 ||
      header_offset > block_length ||
      sizeof(struct tpacket3_hdr) > block_length - header_offset)
    return 0;

  const struct tpacket3_hdr* packet =
      (const struct tpacket3_hdr*)(block + header_offset);
  if (packet->tp_mac < TPACKET3_HDRLEN ||
      packet->tp_nsec >= 1000000000U ||
      packet->tp_snaplen > packet->tp_len)
    return 0;
  if (packet->tp_mac > block_length - header_offset)
    return 0;

  const uint32_t data_offset = header_offset + packet->tp_mac;
  if (packet->tp_snaplen > block_length - data_offset)
    return 0;

  *packet_header = packet;
  *packet_data_offset = data_offset;
  return 1;
}

static inline int argos_tpacket3_validate_next(
    uint32_t block_length, uint32_t current_offset, uint32_t next_offset) {
  if (next_offset < TPACKET_ALIGN(sizeof(struct tpacket3_hdr)) ||
      next_offset % TPACKET_ALIGNMENT != 0 ||
      current_offset > block_length ||
      next_offset > block_length - current_offset)
    return 0;
  return 1;
}

#endif
