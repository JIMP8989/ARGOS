cmake_minimum_required(VERSION 3.21)
project(ARGOS VERSION 2.0.0 LANGUAGES C CXX)

option(ARGOS_BUILD_TESTS "Build native tests" ON)
option(ARGOS_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ARGOS_THREAD_SANITIZER "Enable ThreadSanitizer (separate from ASan/UBSan)" OFF)
option(ARGOS_WITH_NDISAPI "Enable the optional Windows NDISAPI/WinpkFilter capture adapter" OFF)
set(ARGOS_NDISAPI_INCLUDE_DIR "" CACHE PATH "Directory containing the NDISAPI Common.h header")
set(ARGOS_NDISAPI_LIBRARY "" CACHE FILEPATH "Path to the NDISAPI import/static library")

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sanitizers are opt-in because they change runtime/link requirements. ASan and
# UBSan can be combined; TSan must be built separately and is not combined with
# AddressSanitizer. The option is applied to native engine and native tests.
if(ARGOS_SANITIZERS AND ARGOS_THREAD_SANITIZER)
  message(FATAL_ERROR "ARGOS_SANITIZERS and ARGOS_THREAD_SANITIZER are mutually exclusive")
endif()
if(ARGOS_SANITIZERS OR ARGOS_THREAD_SANITIZER)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(FATAL_ERROR "ARGOS sanitizers currently require GCC or Clang")
  endif()
endif()
function(argos_enable_sanitizers target)
  if(ARGOS_SANITIZERS)
    target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
  elseif(ARGOS_THREAD_SANITIZER)
    if(WIN32)
      message(FATAL_ERROR "ThreadSanitizer is not configured for Windows in this project")
    endif()
    target_compile_options(${target} PRIVATE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=thread)
  endif()
endfunction()

find_program(ARGOS_CARGO_EXECUTABLE cargo REQUIRED)
find_package(Threads REQUIRED)
set(ARGOS_RUST_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/rust/Cargo.toml")
set(ARGOS_RUST_TARGET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/rust/target")
if(WIN32)
  set(ARGOS_RUST_STATICLIB "${ARGOS_RUST_TARGET_DIR}/release/argos_protocol.lib")
elseif(APPLE)
  set(ARGOS_RUST_STATICLIB "${ARGOS_RUST_TARGET_DIR}/release/libargos_protocol.a")
else()
  set(ARGOS_RUST_STATICLIB "${ARGOS_RUST_TARGET_DIR}/release/libargos_protocol.a")
endif()
file(GLOB_RECURSE ARGOS_RUST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/rust/src/*.rs")
add_custom_command(
  OUTPUT "${ARGOS_RUST_STATICLIB}"
  COMMAND "${ARGOS_CARGO_EXECUTABLE}" build --manifest-path "${ARGOS_RUST_MANIFEST}" --release --locked
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  DEPENDS "${ARGOS_RUST_MANIFEST}" "${CMAKE_CURRENT_SOURCE_DIR}/rust/Cargo.lock" ${ARGOS_RUST_SOURCES}
  VERBATIM
)
add_custom_target(argos_rust_build DEPENDS "${ARGOS_RUST_STATICLIB}")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(ARGOS_CAPTURE_SOURCE src/capture/argos_capture_linux.c)
elseif(WIN32 AND ARGOS_WITH_NDISAPI)
  if(NOT ARGOS_NDISAPI_INCLUDE_DIR OR NOT EXISTS "${ARGOS_NDISAPI_INCLUDE_DIR}/Common.h")
    message(FATAL_ERROR "ARGOS_WITH_NDISAPI requires ARGOS_NDISAPI_INCLUDE_DIR containing Common.h")
  endif()
  if(NOT ARGOS_NDISAPI_LIBRARY OR NOT EXISTS "${ARGOS_NDISAPI_LIBRARY}")
    message(FATAL_ERROR "ARGOS_WITH_NDISAPI requires ARGOS_NDISAPI_LIBRARY (NDISAPI .lib)")
  endif()
  set(ARGOS_CAPTURE_SOURCE src/capture/argos_capture_windows.c)
else()
  set(ARGOS_CAPTURE_SOURCE src/core/argos_capture_stub.c)
endif()

add_library(argos_engine SHARED
  src/core/argos_engine.cpp
  src/core/argos_buffer_pool.cpp
  src/core/argos_checksum.cpp
  src/core/argos_icmp.cpp
  src/core/argos_ip_reassembly.cpp
  ${ARGOS_CAPTURE_SOURCE}
)
target_include_directories(argos_engine PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
)
target_compile_definitions(argos_engine PRIVATE ARGOS_ENGINE_BUILD)
add_dependencies(argos_engine argos_rust_build)
target_link_libraries(argos_engine PRIVATE "${ARGOS_RUST_STATICLIB}" Threads::Threads)
set_target_properties(argos_engine PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION 2
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_link_libraries(argos_engine PRIVATE dl m rt util)
elseif(WIN32)
  # Rust's MSVC static library references Windows system APIs that must be
  # resolved by the final native shared-library link.
  target_link_libraries(argos_engine PRIVATE ws2_32 userenv ntdll kernel32 synchronization)
  if(ARGOS_WITH_NDISAPI)
    target_include_directories(argos_engine PRIVATE "${ARGOS_NDISAPI_INCLUDE_DIR}")
    target_link_libraries(argos_engine PRIVATE "${ARGOS_NDISAPI_LIBRARY}")
  endif()
endif()

if(MSVC)
  target_compile_options(argos_engine PRIVATE /W4 /WX /permissive-)
else()
  target_compile_options(argos_engine PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

argos_enable_sanitizers(argos_engine)

if(ARGOS_BUILD_TESTS)
  enable_testing()
  target_compile_definitions(argos_engine PRIVATE ARGOS_BUILD_TESTS=1)
  target_include_directories(argos_engine PRIVATE tests/native)

  add_executable(argos_native_tests tests/native/test_engine.cpp)
  target_include_directories(argos_native_tests PRIVATE tests/native)
  target_link_libraries(argos_native_tests PRIVATE argos_engine)
  add_test(NAME argos_native_tests COMMAND argos_native_tests)
  argos_enable_sanitizers(argos_native_tests)

  add_executable(argos_buffer_pool_tests
    tests/native/test_buffer_pool.cpp
    src/core/argos_buffer_pool.cpp
  )
  target_include_directories(argos_buffer_pool_tests PRIVATE src/core)
  target_link_libraries(argos_buffer_pool_tests PRIVATE Threads::Threads)
  add_test(NAME argos_buffer_pool_tests COMMAND argos_buffer_pool_tests)
  argos_enable_sanitizers(argos_buffer_pool_tests)

  add_executable(argos_checksum_tests
    tests/native/test_checksum.cpp
    src/core/argos_checksum.cpp
  )
  target_include_directories(argos_checksum_tests PRIVATE src/core)
  add_test(NAME argos_checksum_tests COMMAND argos_checksum_tests)
  argos_enable_sanitizers(argos_checksum_tests)

  add_executable(argos_ip_reassembly_tests
    tests/native/test_ip_reassembly.cpp
    src/core/argos_ip_reassembly.cpp
    src/core/argos_buffer_pool.cpp
  )
  target_include_directories(argos_ip_reassembly_tests PRIVATE src/core)
  target_link_libraries(argos_ip_reassembly_tests PRIVATE Threads::Threads)
  add_test(NAME argos_ip_reassembly_tests COMMAND argos_ip_reassembly_tests)
  argos_enable_sanitizers(argos_ip_reassembly_tests)

  add_executable(argos_icmp_tests
    tests/native/test_icmp.cpp
    src/core/argos_icmp.cpp
  )
  target_include_directories(argos_icmp_tests PRIVATE src/core)
  add_test(NAME argos_icmp_tests COMMAND argos_icmp_tests)
  argos_enable_sanitizers(argos_icmp_tests)

  add_executable(argos_capture_config_tests tests/native/test_capture_config.cpp)
  target_include_directories(argos_capture_config_tests PRIVATE include src/capture)
  add_test(NAME argos_capture_config_tests COMMAND argos_capture_config_tests)
  argos_enable_sanitizers(argos_capture_config_tests)

  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(argos_tpacket3_tests tests/native/test_tpacket3.cpp)
    target_include_directories(argos_tpacket3_tests PRIVATE src/capture)
    add_test(NAME argos_tpacket3_tests COMMAND argos_tpacket3_tests)
    argos_enable_sanitizers(argos_tpacket3_tests)
  endif()
endif()
