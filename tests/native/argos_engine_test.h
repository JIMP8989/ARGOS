#ifndef ARGOS_ENGINE_TEST_H
#define ARGOS_ENGINE_TEST_H

#include "argos/argos_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Test-only seam: simulates a live capture reference without opening a raw socket. */
ARGOS_API int32_t ARGOS_CALL argos_engine_test_acquire_capture(argos_engine* engine);
ARGOS_API int32_t ARGOS_CALL argos_engine_test_release_capture(argos_engine* engine);

#ifdef __cplusplus
}
#endif

#endif
