#include "argos/argos_abi.h"

/* Windows NDISAPI and macOS capture adapters are not yet implemented. */
int32_t ARGOS_CALL argos_capture_open(const char* interface_name) {
  if (interface_name == NULL || interface_name[0] == '\0') return ARGOS_STATUS_INVALID_ARGUMENT;
  return ARGOS_STATUS_UNSUPPORTED;
}

int32_t ARGOS_CALL argos_capture_start(
    const char* interface_name, const argos_capture_config* config,
    argos_packet_callback callback, void* user_data, argos_capture** out_capture) {
  (void)config; (void)user_data;
  if (out_capture == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_capture = NULL;
  if (interface_name == NULL || interface_name[0] == '\0' || callback == NULL)
    return ARGOS_STATUS_INVALID_ARGUMENT;
  return ARGOS_STATUS_UNSUPPORTED;
}

int32_t ARGOS_CALL argos_capture_start_engine(
    const char* interface_name, const argos_capture_config* config,
    argos_engine* engine, argos_capture** out_capture) {
  (void)config;
  if (out_capture == NULL) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_capture = NULL;
  if (interface_name == NULL || interface_name[0] == '\0' || engine == NULL)
    return ARGOS_STATUS_INVALID_ARGUMENT;
  return ARGOS_STATUS_UNSUPPORTED;
}

int32_t ARGOS_CALL argos_capture_get_stats(argos_capture* capture, argos_capture_stats* out_stats) {
  (void)capture; (void)out_stats;
  return ARGOS_STATUS_UNSUPPORTED;
}

void ARGOS_CALL argos_capture_stop(argos_capture* capture) {
  (void)capture;
}
