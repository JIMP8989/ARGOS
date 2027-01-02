# Estrategia de sanitizers y fuzzing de parsers

## 1. Configuraciones CMake

Opciones separadas:
- ASan + UBSan: `-DARGOS_SANITIZERS=ON`
- TSan: `-DARGOS_THREAD_SANITIZER=ON`

No activar ambas en un mismo directorio de build. TSan se ejecuta solo en Ubuntu/Linux CI.

Reproducir ASan/UBSan:

```powershell
cmake -S . -B build-asan -DARGOS_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan --parallel 2
ctest --test-dir build-asan --output-on-failure
```

Reproducir TSan en Linux:

```bash
cmake -S . -B build-tsan -DARGOS_THREAD_SANITIZER=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-tsan --parallel 2
ctest --test-dir build-tsan --output-on-failure
```

## 2. Fuzz targets Rust

El paquete independiente `rust/fuzz` contiene:
- `http1`: `parse_http1_request_bytes`
- `dns`: `parse_dns_question`
- `tls_client_hello`: `parse_tls_client_hello_sni`

Cada smoke CI ejecuta 1.000 iteraciones libFuzzer, entrada máxima 64 KiB y timeout de cinco minutos.

Desde directorio `rust`, con Rust nightly y cargo-fuzz:

```bash
cargo fuzz run http1 -- -runs=1000 -max_len=65536 -timeout=5
cargo fuzz run dns -- -runs=1000 -max_len=65536 -timeout=5
cargo fuzz run tls_client_hello -- -runs=1000 -max_len=65536 -timeout=5
```

## 3. Evidencia y límites

- CONFIGURED: workflow/targets existen.
- PASS: run específico completado sin reporte sanitizer ni crash.
- NOT RUN: no existe run coincidente.
- NOT VERIFIED: no hay resultado físico HP OMEN.

Run 53250783441: ASan+UBSan y TSan PASS, CTest 7/7 cada uno, logs revisados sin diagnóstico. Run 53250783473: HTTP/1, DNS y TLS ClientHello completaron 1.000 iteraciones cada uno sin crash. Son workflows no bloqueantes y no requeridos por Ruleset.

Smoke 1.000 iteraciones no demuestra corrección del parser ni sustituye fuzz sostenido, corpus retenido, triage de crashes y regresiones. L6 local HP OMEN permanece NOT RUN.
