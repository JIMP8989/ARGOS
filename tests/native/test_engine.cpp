#include "argos/argos_abi.h"
#include <cassert>
#include <cstring>
int main() {
  assert(argos_abi_version() == ARGOS_ABI_VERSION);
  argos_engine_config config{sizeof(argos_engine_config), ARGOS_ABI_VERSION, 4096, 0};
  argos_engine* engine = nullptr;
  assert(argos_engine_create(&config, &engine) == ARGOS_STATUS_OK && engine != nullptr);
  argos_engine_info info{}; info.struct_size = sizeof(info);
  assert(argos_engine_get_info(engine, &info) == ARGOS_STATUS_OK);
  assert(info.abi_version == ARGOS_ABI_VERSION && std::strcmp(info.version, "2.0.0") == 0);
  argos_engine_destroy(engine);
  config.abi_version = 0;
  assert(argos_engine_create(&config, &engine) == ARGOS_STATUS_UNSUPPORTED && engine == nullptr);
  assert(argos_capture_open("test0") == ARGOS_STATUS_UNSUPPORTED);
  assert(argos_capture_open(nullptr) == ARGOS_STATUS_INVALID_ARGUMENT);
  return 0;
}
