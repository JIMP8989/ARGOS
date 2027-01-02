#ifndef ARGOS_CAPTURE_DIRECTION_INTERNAL_H
#define ARGOS_CAPTURE_DIRECTION_INTERNAL_H

#include "argos/argos_abi.h"
#include <stddef.h>
#include <stdint.h>

#ifndef ENOPROTOOPT
#define ENOPROTOOPT 92
#endif

enum argos_capture_filter_result {
  ARGOS_CAPTURE_FILTER_FATAL = -1,
  ARGOS_CAPTURE_FILTER_APPLIED = 0,
  ARGOS_CAPTURE_FILTER_FALLBACK_REQUIRED = 1,
  ARGOS_CAPTURE_FILTER_DEGRADED = 2
};

static inline int argos_capture_config_read_flags(
    const argos_capture_config* config, uint32_t* capture_flags) {
  if (capture_flags == NULL) return 0;
  *capture_flags = 0;
  if (config == NULL) return 1;
  const uint32_t legacy_size =
      (uint32_t)offsetof(argos_capture_config, capture_flags);
  if (config->struct_size < legacy_size) return 0;
  if (config->struct_size > legacy_size &&
      config->struct_size < (uint32_t)sizeof(argos_capture_config))
    return 0;
  if (config->struct_size >= (uint32_t)sizeof(argos_capture_config))
    *capture_flags = config->capture_flags;
  if ((*capture_flags & ~ARGOS_CAPTURE_FLAG_DIRECTION_MASK) != 0) return 0;
  return 1;
}

static inline uint32_t argos_capture_normalize_direction(uint32_t flags) {
  const uint32_t direction = flags & ARGOS_CAPTURE_FLAG_DIRECTION_MASK;
  return direction == 0 ? ARGOS_CAPTURE_FLAG_INCOMING : direction;
}

static inline int argos_capture_ignore_outgoing_result(
    int syscall_result, int syscall_errno) {
  if (syscall_result == 0) return ARGOS_CAPTURE_FILTER_APPLIED;
  if (syscall_errno == ENOPROTOOPT)
    return ARGOS_CAPTURE_FILTER_FALLBACK_REQUIRED;
  return ARGOS_CAPTURE_FILTER_FATAL;
}

static inline int argos_capture_fallback_filter_result(
    int syscall_result, uint32_t* stats_flags) {
  if (syscall_result == 0) return ARGOS_CAPTURE_FILTER_APPLIED;
  if (stats_flags != NULL)
    *stats_flags |= ARGOS_CAPTURE_STATS_OUTGOING_NOT_EXCLUDED;
  return ARGOS_CAPTURE_FILTER_DEGRADED;
}

#endif
