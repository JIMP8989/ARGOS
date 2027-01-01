#include "argos/argos_abi.h"
#include <algorithm>
#include <cstdio>
#include <new>
struct argos_engine { uint32_t max_flows; uint32_t flags; };
extern "C" uint32_t ARGOS_CALL argos_abi_version(void) { return ARGOS_ABI_VERSION; }
extern "C" int32_t ARGOS_CALL argos_engine_create(const argos_engine_config* config, argos_engine** out_engine) {
  if (out_engine == nullptr) return ARGOS_STATUS_INVALID_ARGUMENT;
  *out_engine = nullptr;
  if (config == nullptr || config->struct_size < sizeof(argos_engine_config)) return ARGOS_STATUS_INVALID_ARGUMENT;
  if (config->abi_version != ARGOS_ABI_VERSION) return ARGOS_STATUS_UNSUPPORTED;
  const uint32_t max_flows = std::clamp(config->max_flows, 1u, 1'000'000u);
  auto* engine = new (std::nothrow) argos_engine{max_flows, config->flags};
  if (engine == nullptr) return ARGOS_STATUS_INTERNAL_ERROR;
  *out_engine = engine;
  return ARGOS_STATUS_OK;
}
extern "C" void ARGOS_CALL argos_engine_destroy(argos_engine* engine) { delete engine; }
extern "C" int32_t ARGOS_CALL argos_engine_get_info(argos_engine* engine, argos_engine_info* out_info) {
  if (engine == nullptr || out_info == nullptr || out_info->struct_size < sizeof(argos_engine_info)) return ARGOS_STATUS_INVALID_ARGUMENT;
  out_info->abi_version = ARGOS_ABI_VERSION;
  std::snprintf(out_info->version, sizeof(out_info->version), "%s", "2.0.0");
  std::snprintf(out_info->build_id, sizeof(out_info->build_id), "%s", "source-build");
  return ARGOS_STATUS_OK;
}
