#include "argos/argos_abi.h"
/* Live capture is not claimed until platform adapters exist. */
int32_t ARGOS_CALL argos_capture_open(const char* interface_name) {
  if (interface_name == NULL || interface_name[0] == '\0') return ARGOS_STATUS_INVALID_ARGUMENT;
  return ARGOS_STATUS_UNSUPPORTED;
}
