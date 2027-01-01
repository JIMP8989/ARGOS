#!/usr/bin/env bash
# ARGOS v2 orchestrator for Linux and macOS. Only implemented capabilities are exposed.
set -Eeuo pipefail
IFS=$'\n\t'
ARGOS_VERSION="2.0.0"
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)"
BUILD_DIR="$ROOT/build"
DIST_DIR="$ROOT/dist"
RUST_MANIFEST="$ROOT/rust/Cargo.toml"
DOTNET_PROJECT="$ROOT/dotnet/Argos.Control/Argos.Control.csproj"
BUILD_CONFIG="Release"
if [[ -t 1 ]]; then
  C_CYAN=$'\033[36m'; C_GREEN=$'\033[32m'; C_YELLOW=$'\033[33m'
  C_RED=$'\033[31m'; C_GRAY=$'\033[90m'; C_RESET=$'\033[0m'
else
  C_CYAN=''; C_GREEN=''; C_YELLOW=''; C_RED=''; C_GRAY=''; C_RESET=''
fi
step() { printf '%s▶%s %s\n' "$C_CYAN" "$C_RESET" "$*"; }
ok() { printf '  %s[PASS]%s %s\n' "$C_GREEN" "$C_RESET" "$*"; }
warn() { printf '  %s[WARN]%s %s\n' "$C_YELLOW" "$C_RESET" "$*"; }
err() { printf '  %s[FAIL]%s %s\n' "$C_RED" "$C_RESET" "$*" >&2; }
info() { printf '  %s[INFO]%s %s\n' "$C_GRAY" "$C_RESET" "$*"; }
section() { printf '\n%s═══ %s ═══%s\n' "$C_CYAN" "$1" "$C_RESET"; }
die() { err "$*"; exit 1; }
require() { command -v "$1" >/dev/null 2>&1 || die "Required command not found: $1"; }
run_checked() {
  local exe="$1"; shift
  require "$exe"
  "$exe" "$@"
  local status=$?
  (( status == 0 )) || die "$exe failed with exit code $status"
}
platform_name() {
  case "$(uname -s)" in
    Linux) printf 'Linux' ;;
    Darwin) printf 'macOS' ;;
    *) die "Unsupported platform: $(uname -s). Linux and macOS are supported." ;;
  esac
}
parallel_jobs() {
  if command -v nproc >/dev/null 2>&1; then nproc
  elif command -v sysctl >/dev/null 2>&1; then sysctl -n hw.ncpu
  else printf '4\n'; fi
}
native_library() {
  local name pattern library
  case "$(uname -s)" in
    Linux) name='libargos_engine.so'; pattern='libargos_engine.so*' ;;
    Darwin) name='libargos_engine.dylib'; pattern='libargos_engine*.dylib' ;;
    *) return 1 ;;
  esac
  [[ -d "$BUILD_DIR" ]] || return 1
  library="$(find "$BUILD_DIR" -name "$name" -print -quit 2>/dev/null || true)"
  if [[ -n "$library" ]]; then printf '%s\n' "$library"; return 0; fi
  # CMake may emit only a fully versioned soname on some generators/platforms.
  library="$(find "$BUILD_DIR" -type f -name "$pattern" -print -quit 2>/dev/null || true)"
  [[ -n "$library" ]] || return 1
  ln -sf "$library" "$BUILD_DIR/$name"
  printf '%s\n' "$BUILD_DIR/$name"
}
set_native_path() {
  local library="$1" directory
  [[ -f "$library" ]] || die "Native library does not exist: $library"
  directory="$(cd -- "$(dirname -- "$library")" && pwd -P)"
  case "$(uname -s)" in
    Linux) export LD_LIBRARY_PATH="$directory${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ;;
    Darwin) export DYLD_LIBRARY_PATH="$directory${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}" ;;
  esac
}
check_toolchain() {
  local missing=0 tool version
  for tool in cmake ctest cargo rustc dotnet cc c++; do
    if command -v "$tool" >/dev/null 2>&1; then
      version="$("$tool" --version 2>&1 | head -n 1 || true)"
      ok "$tool: ${version:-available}"
    else
      err "$tool: NOT FOUND"; missing=1
    fi
  done
  (( missing == 0 )) || die 'One or more required build tools are missing.'
}
cmd_setup() {
  section 'Setup'
  platform_name >/dev/null
  step 'Checking required toolchains'; check_toolchain
  step 'Preparing local directories'
  mkdir -p "$BUILD_DIR" "$DIST_DIR" "$ROOT/logs" "$ROOT/tests/fixtures"
  ok 'Directories prepared. No system packages, drivers or privileged components were installed.'
  if [[ "$(uname -s)" == 'Linux' ]]; then ok 'Linux AF_PACKET/TPACKET_V3 capture is implemented; live capture requires CAP_NET_RAW.'; else warn 'macOS capture is not implemented.'; fi
}
cmd_doctor() {
  section 'Doctor — Environment Diagnostics'
  info "OS: $(uname -srm)"
  info "Bash: $BASH_VERSION"
  info "ARGOS version: $ARGOS_VERSION"
  step 'Toolchains'
  local tool
  for tool in cmake ctest cargo rustc dotnet cc c++ git; do
    if command -v "$tool" >/dev/null 2>&1; then
      info "$tool: $("$tool" --version 2>&1 | head -n 1 || true)"
    else
      warn "$tool: NOT FOUND"
    fi
  done
  step 'Repository layout'
  local path
  for path in CMakeLists.txt include/argos/argos_abi.h src/core/argos_engine.cpp \
    src/core/argos_capture_stub.c src/capture/argos_capture_linux.c \
    src/capture/argos_capture_windows.c tests/native/test_engine.cpp rust/Cargo.toml \
    dotnet/Argos.Control/Argos.Control.csproj; do
    if [[ -f "$ROOT/$path" ]]; then ok "$path"; else warn "Missing: $path"; fi
  done
  step 'Build artifacts'
  local library
  library="$(native_library || true)"
  if [[ -n "$library" ]]; then ok "Native library: $library"; else info 'Native library: not built'; fi
  if [[ "$(uname -s)" == 'Linux' ]]; then ok 'Linux TPACKET_V3 capture source is present.'; else warn 'macOS uses the unsupported capture adapter.'; fi
}
cmd_build() {
  section 'Build — C/C++ + Rust + .NET'
  platform_name >/dev/null; check_toolchain
  [[ -f "$RUST_MANIFEST" ]] || die "Rust manifest not found: $RUST_MANIFEST"
  [[ -f "$DOTNET_PROJECT" ]] || die ".NET project not found: $DOTNET_PROJECT"
  local jobs library; jobs="$(parallel_jobs)"
  step 'Configuring native C/C++ engine'
  run_checked cmake -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_CONFIG" -DARGOS_BUILD_TESTS=ON
  step 'Building native shared library and tests'
  run_checked cmake --build "$BUILD_DIR" --config "$BUILD_CONFIG" --parallel "$jobs"
  step 'Building Rust protocol library'
  run_checked cargo build --manifest-path "$RUST_MANIFEST" --release --locked
  step 'Building .NET control plane'
  run_checked dotnet build "$DOTNET_PROJECT" --configuration "$BUILD_CONFIG" --nologo
  library="$(native_library || true)"
  [[ -n "$library" ]] || die 'Build did not produce the expected native shared library.'
  ok "Native library: $library"
  ok 'All implemented build targets completed.'
}
cmd_test() {
  section 'Test — Implemented Test Suites'
  cmd_build
  step 'C/C++ native tests'
  run_checked ctest --test-dir "$BUILD_DIR" -C "$BUILD_CONFIG" --output-on-failure --no-tests=error
  step 'Rust unit tests'
  run_checked cargo test --manifest-path "$RUST_MANIFEST" --locked
  step '.NET-to-native ABI integration smoke test'
  local library; library="$(native_library)"; set_native_path "$library"
  run_checked dotnet run --project "$DOTNET_PROJECT" --configuration "$BUILD_CONFIG" --no-build -- self-test
  ok 'All implemented test suites passed.'
}
cmd_run() {
  if (($# < 1)); then die 'Specify self-test, doctor, interfaces or capture.'; fi
  case "$1" in self-test|doctor|interfaces|capture|help|--help) ;; *) die "Unsupported control-plane command: $1" ;; esac
  local library app
  library="$(native_library || true)"
  app="$ROOT/dotnet/Argos.Control/bin/$BUILD_CONFIG/net8.0/Argos.Control.dll"
  if [[ -z "$library" || ! -f "$app" ]]; then
    warn 'Native library or .NET control-plane build is missing; building required targets first.'
    cmd_build; library="$(native_library)"
  fi
  set_native_path "$library"
  run_checked dotnet run --project "$DOTNET_PROJECT" --configuration "$BUILD_CONFIG" --no-build -- "$@"
}
cmd_dev() {
  section 'Dev — Build + Run'
  cmd_build
  if (($# == 0)); then set -- self-test; fi
  cmd_run "$@"
}
cmd_release() {
  section 'Release — Unsigned Candidate'
  cmd_test
  local os arch rid output library
  os="$(uname -s)"; arch="$(uname -m)"
  case "$arch" in
    x86_64|amd64) arch='x64' ;;
    arm64|aarch64) arch='arm64' ;;
    *) die "Unsupported release architecture: $arch" ;;
  esac
  case "$os" in
    Linux) rid="linux-$arch" ;;
    Darwin) rid="osx-$arch" ;;
    *) die "Unsupported release platform: $os" ;;
  esac
  output="$DIST_DIR/$rid"; mkdir -p "$output"
  step "Publishing self-contained .NET application for $rid"
  run_checked dotnet publish "$DOTNET_PROJECT" --configuration "$BUILD_CONFIG" --runtime "$rid" \
    --self-contained true -p:PublishSingleFile=true -p:PublishTrimmed=false -o "$output" --nologo
  library="$(native_library || true)"
  [[ -n "$library" ]] || die 'Cannot stage release: native shared library is missing.'
  cp -f "$library" "$output/"
  ok "Release candidate staged: $output"
  warn 'Unsigned candidate only. Validate on target OS and hardware before distribution.'
  info 'Staged files:'; find "$output" -maxdepth 1 -type f -exec ls -lh {} \;
}
cmd_clean() {
  section 'Clean'
  local target
  for target in build dist rust/target dotnet/Argos.Control/bin dotnet/Argos.Control/obj; do
    if [[ -e "$ROOT/$target" ]]; then rm -rf -- "$ROOT/$target"; ok "Removed $target"; fi
  done
}
cmd_help() {
  cat <<HELP
ARGOS v$ARGOS_VERSION — Linux/macOS orchestrator
Commands:
  setup    Check prerequisites and prepare local directories
  doctor   Diagnose toolchains, source layout and build artifacts
  build    Build native C/C++, Rust and .NET projects
  test     Build and run CTest, Rust and .NET/native ABI tests
  run      Run control-plane commands: self-test, doctor, interfaces, capture
  dev      Build and run (defaults to self-test)
  release  Test and stage an unsigned .NET + native candidate
  clean    Remove generated build artifacts
  help     Show this help
Examples:
  ./argos.sh doctor
  ./argos.sh build
  ./argos.sh test
  ./argos.sh run self-test
  ./argos.sh dev self-test
  ./argos.sh release
Platform limits: Linux live capture is implemented but not hardware-accepted; Windows NDISAPI is unverified; macOS uses the unsupported stub. Not implemented: TCP reassembly, Flow Manager, benchmarks,
packet decoding, TCP reassembly, flow tracking and protocol analyzers.
HELP
}
main() {
  local command="${1:-help}"
  if (($# > 0)); then shift; fi
  case "$command" in
    setup) cmd_setup "$@" ;;
    doctor) cmd_doctor "$@" ;;
    build) cmd_build "$@" ;;
    test) cmd_test "$@" ;;
    run) cmd_run "$@" ;;
    dev) cmd_dev "$@" ;;
    release) cmd_release "$@" ;;
    clean) cmd_clean "$@" ;;
    help|-h|--help) cmd_help ;;
    bench) die 'Benchmarks are not configured in this repository revision.' ;;
    *) die "Unknown command: $command. Run './argos.sh help'." ;;
  esac
}
main "$@"
