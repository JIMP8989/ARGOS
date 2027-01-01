#ifndef ARGOS_ENGINE_INTERNAL_H
#define ARGOS_ENGINE_INTERNAL_H

#include "argos/argos_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Internal cross-translation-unit lifetime hooks; not part of the public ABI. */
int32_t ARGOS_CALL argos_engine_capture_acquire_internal(argos_engine* engine);
int32_t ARGOS_CALL argos_engine_capture_release_internal(argos_engine* engine);

#ifdef __cplusplus
}
#endif

#endif
