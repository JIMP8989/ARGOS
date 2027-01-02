#include <cerrno>
#include "argos_capture_direction_internal.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifndef ENOPROTOOPT
#define ENOPROTOOPT 92
#endif

#define CHECK(expression) do { if (!(expression)) { \
  std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expression); \
  std::exit(EXIT_FAILURE); \
} } while (false)

namespace {

struct LegacyCaptureStatsLayout {
  uint32_t struct_size;
  uint32_t flags;
  uint64_t packets_delivered;
  uint64_t bytes_delivered;
  uint64_t kernel_packets;
  uint64_t kernel_drops;
  uint64_t queue_freezes;
};
static_assert(sizeof(LegacyCaptureStatsLayout) ==
              offsetof(argos_capture_stats, malformed_blocks),
              "malformed_blocks must remain an appended ABI field");
static_assert(sizeof(argos_capture_stats) ==
              offsetof(argos_capture_stats, malformed_blocks) + sizeof(uint64_t),
              "capture stats extension must append exactly one uint64_t");
void test_capture_mode_parse() {
  argos_capture_config config{};
  uint32_t flags = 99;
  CHECK(argos_capture_config_read_flags(nullptr, &flags));
  CHECK(flags == 0);
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_INCOMING);

  config.struct_size = sizeof(config);
  CHECK(argos_capture_config_read_flags(&config, &flags));
  CHECK(flags == 0);
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_INCOMING);

  config.capture_flags = ARGOS_CAPTURE_FLAG_INCOMING;
  CHECK(argos_capture_config_read_flags(&config, &flags));
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_INCOMING);

  config.capture_flags = ARGOS_CAPTURE_FLAG_OUTGOING;
  CHECK(argos_capture_config_read_flags(&config, &flags));
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_OUTGOING);

  config.capture_flags = ARGOS_CAPTURE_FLAG_BOTH;
  CHECK(argos_capture_config_read_flags(&config, &flags));
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_BOTH);

  config.capture_flags = 0x80000000U;
  CHECK(!argos_capture_config_read_flags(&config, &flags));

  config.capture_flags = 0;
  config.struct_size = (uint32_t)offsetof(argos_capture_config, capture_flags) + 1U;
  CHECK(!argos_capture_config_read_flags(&config, &flags));

  config.struct_size = (uint32_t)offsetof(argos_capture_config, capture_flags);
  CHECK(argos_capture_config_read_flags(&config, &flags));
  CHECK(flags == 0);
  CHECK(argos_capture_normalize_direction(flags) == ARGOS_CAPTURE_FLAG_INCOMING);
}

void test_capture_ignore_outgoing_unsupported() {
  uint32_t stats_flags = 0;
  CHECK(argos_capture_ignore_outgoing_result(-1, ENOPROTOOPT, ENOPROTOOPT) ==
        ARGOS_CAPTURE_FILTER_FALLBACK_REQUIRED);
  CHECK(argos_capture_fallback_filter_result(-1, &stats_flags) ==
        ARGOS_CAPTURE_FILTER_DEGRADED);
  CHECK((stats_flags & ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED) != 0);

  stats_flags = 0;
  CHECK(argos_capture_ignore_outgoing_result(0, 0, ENOPROTOOPT) ==
        ARGOS_CAPTURE_FILTER_APPLIED);
  CHECK(argos_capture_fallback_filter_result(0, &stats_flags) ==
        ARGOS_CAPTURE_FILTER_APPLIED);
  CHECK(stats_flags == 0);
  CHECK(argos_capture_ignore_outgoing_result(-1, EIO, ENOPROTOOPT) ==
        ARGOS_CAPTURE_FILTER_FATAL);
}
}

int main() {
  test_capture_mode_parse();
  test_capture_ignore_outgoing_unsupported();
  return 0;
}
