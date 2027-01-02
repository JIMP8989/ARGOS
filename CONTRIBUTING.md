# Contribuir a ARGOS

## 1. Flujo del repositorio

- `main` es la única rama canónica de integración.
- Crear una rama de trabajo acotada desde el `main` vigente y abrir un Pull Request hacia `main`.
- Nunca hacer push directo, force-push, borrar `main`, desactivar su Ruleset ni usar un actor de bypass.
- La observación del Ruleset Protect main indica integración mediante PR y ocho verificaciones requeridas. Releer el Ruleset antes de cada merge; no eludir protección.
- No fusionar con verificaciones pendientes/fallidas, conflictos o diff fuera del alcance.
- Tras el merge, eliminar la rama de trabajo cuando esté permitido y verificar que la referencia remota desapareció. No afirmar limpieza sin confirmación.
- No versionar árboles de build, capturas locales, payloads, credenciales, tokens ni rutas específicas de una máquina.

## 2. Antes de cambiar código

1. Leer README, SECURITY, arquitectura, flujo de datos y contrato del módulo.
2. Inspeccionar implementación y pruebas actuales; extender módulos existentes en lugar de duplicarlos.
3. Definir contrato, ownership, concurrencia, límites, errores y compatibilidad.
4. Identificar pruebas negativas, de frontera, regresión e integración.
5. Los cambios ABI pública deben ser aditivos/versionados y probar compatibilidad de tamaños de estructura.

## 3. Verificación local requerida

Ejecutar las verificaciones aplicables sin ocultar errores:

```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cargo test --manifest-path rust/Cargo.toml --locked
dotnet build dotnet/Argos.Control/Argos.Control.csproj -c Release
dotnet run --project dotnet/Argos.Control.Tests -c Release
cd argos-studio
npm ci
npm run typecheck
npm run build
```

El proyecto .NET de pruebas es una prueba ligera de contrato, no una suite completa de framework. Usar el comando real soportado por el proyecto. Ejecutar `scripts/verify-local.ps1` o `scripts/verify-local.sh` para la verificación orquestada.

## 4. Expectativas de prueba

- Nativo: frames truncados/malformados, aritmética de offsets, VLAN, extensiones IPv6, fragmentos, lifecycle, shutdown, carreras y agotamiento.
- Rust: entradas incompletas/malformadas, límites, loops de compresión, framing ambiguo y validación FFI.
- ABI/.NET: versión ABI, layouts, handles inválidos, carga de biblioteca, lifecycle y cancelación.
- Studio: separación DEMO/LIVE, carga/vacío/error/offline/reconexión, teclado, movimiento reducido y diseño adaptable.
- Integración: camino real productor-consumidor; probar un parser aislado no es E2E.
- Seguridad: fuzz de entradas no confiables, sanitizers separados, secretos, logging, filesystem y exposición de red.

## 5. Evidencia en Pull Requests

Incluir propósito, alcance, archivos/módulos, cambios de comportamiento/compatibilidad, comandos exactos, SO/toolchain, SHA, códigos de salida, conteos, logs, casos no ejecutados, riesgos de recursos, seguridad y privacidad.

Usar con precisión: PLANNED, IMPLEMENTED, PARTIAL, PASS, FAIL, NOT RUN, BLOCKED, SIMULATED, VERIFIED y ACCEPTED. No usar PASS para pruebas no ejecutadas ni ACCEPTED sin el gate completo.

## 6. Reglas entre lenguajes

- Frontera pública: `include/argos/argos_abi.h`; C linkage, calling convention explícita, handles opacos, tipos de layout fijo y validación de tamaño/versión.
- FFI Rust interna y separada; no exponer memoria propiedad de Rust.
- Los bytes del callback de captura son prestados durante el callback; consumidores asíncronos deben copiar a buffers acotados.
- .NET debe detener/unir la captura nativa antes de liberar handles.
- Studio se comunica con el control plane .NET, nunca directamente con ABI nativa.

## 7. Documentación

Cuando cambie el comportamiento, actualizar en el mismo PR README, arquitectura, flujo de datos, catálogo, seguridad, estrategia de pruebas y diseño del módulo afectado. Mantener hechos históricos fechados; no reescribirlos como si una prueba posterior hubiera ocurrido antes.

## 8. Evidencia vigente observada

Main `923337f9428cdf5681f09e12aebcec66332ba2ca`; CI push #277 (ID 53251519130) completed/success, 8/8. Esto acredita solo los jobs configurados en ese SHA. No acredita captura física, driver NDISAPI, rendimiento ni aceptación del producto.
