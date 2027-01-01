# Contributing

Run before submitting changes:
```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cargo test --manifest-path rust/Cargo.toml
dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release
```

Never mask failing commands with `|| true` or success fallbacks. Keep the public C ABI versioned, test malformed input, document platform prerequisites, and distinguish implementation from stubs/planned work.
