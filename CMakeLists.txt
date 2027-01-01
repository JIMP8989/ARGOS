cmake_minimum_required(VERSION 3.21)
project(ARGOS VERSION 2.0.0 LANGUAGES C CXX)

option(ARGOS_BUILD_TESTS "Build native tests" ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(ARGOS_CAPTURE_SOURCE src/capture/argos_capture_linux.c)
  find_package(Threads REQUIRED)
else()
  # Windows NDISAPI and macOS capture backends are explicit unsupported stubs for now.
  set(ARGOS_CAPTURE_SOURCE src/core/argos_capture_stub.c)
endif()

add_library(argos_engine SHARED
  src/core/argos_engine.cpp
  ${ARGOS_CAPTURE_SOURCE}
)
target_include_directories(argos_engine PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_definitions(argos_engine PRIVATE ARGOS_ENGINE_BUILD)
set_target_properties(argos_engine PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION 2
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_link_libraries(argos_engine PRIVATE Threads::Threads)
endif()

if(MSVC)
  target_compile_options(argos_engine PRIVATE /W4 /WX /permissive-)
else()
  target_compile_options(argos_engine PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(ARGOS_BUILD_TESTS)
  enable_testing()
  add_executable(argos_native_tests tests/native/test_engine.cpp)
  target_link_libraries(argos_native_tests PRIVATE argos_engine)
  add_test(NAME argos_native_tests COMMAND argos_native_tests)
endif()
