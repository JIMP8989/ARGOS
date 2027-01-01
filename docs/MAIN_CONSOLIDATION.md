# ARGOS — Consolidación canónica en main

Fecha de auditoría: 2027-01-01

## Decisión de repositorio

`main` es la única rama canónica para desarrollo, integración, documentación y CI. Los cambios futuros deben publicarse directamente en `main`. No crear ramas de trabajo ni pull requests para el flujo ordinario.

## Consolidación ARGOS

PR #2–#9, #11 y #12 están MERGED en `main`; PR #10 está cerrada como supersedida. No hay PRs abiertas.

Los cambios consolidados incluyen:
- ARG-009, ARG-012, ARG-013 y ARG-016, además de la transparencia sobre NDISAPI.
- Scripts de verificación local Windows/Unix.
- Diseños documentales de TCP reassembly y modos de captura Linux; ambos siguen sin implementación.
- Protección del ciclo de vida engine/capture y test sintético de ARG-010.
- Estado de rectificación y estrategia de pruebas.

## Correcciones verificadas directamente en main

Los siguientes defectos se corrigieron directamente en `main`, sin crear ramas:
- Inicialización de `argos_engine`: zero-initialization y asignación explícita de configuración para cumplir `-Werror=missing-field-initializers`.
- Studio: parámetro de callback no utilizado eliminado y estado `checkingApi` pasado correctamente a Settings.
- Enlace MSVC de Rust staticlib: dependencias Windows explícitas `ws2_32`, `userenv`, `ntdll`, `kernel32` y `synchronization`.
- Orquestador PowerShell: comprobación de disponibilidad de herramientas separada de la comprobación de exit code de comandos de build/test.

## CI verificada

Run #238: PASS, 8/8 jobs, sobre commit de código `ae7fc8ec2fbe89c673efeb542b6c03ab271a4472`.
- Native Ubuntu y Windows: configure/build y CTest 5/5 PASS.
- Bash orchestrator Ubuntu y macOS: suites completas PASS (CTest 5/5, 13 tests Rust y ABI smoke test).
- PowerShell orchestrator Windows: suite y comando `interfaces` PASS.
- Rust, .NET/contrato JSON y Studio production build: PASS.

[Ejecución CI #238](https://github.com/JIMP8989/ARGOS/actions/runs/53201671379)

La actualización documental actual se realiza en un commit separado con `[skip ci]` para no consumir otra ejecución completa: no modifica código ni invalida la evidencia del commit de código verificado.

## Límites técnicos

- NDISAPI/WinpkFilter y captura Windows física: NOT VERIFIED.
- Captura Linux física: NOT RUN.
- TCP reassembly y Flow Manager: NOT IMPLEMENTED.
- Modos de captura Linux: diseño documentado, no implementado.
- Benchmarks 1 Gbps, p99 y RSS: NOT MEASURED.
- Ejecución en HP OMEN: NOT RUN.

## Auditoría de ramas remotas

No hay PRs abiertas. Las siete refs remotas restantes se compararon con el árbol actual de `main`:

- `docs/ARG-013-align-capability-documentation`: dos commits exclusivos de documentación antigua, sustituidos por documentos actuales en main.
- `fix/ARG-002-mark-windows-capture-unverified`: commits contenidos en main.
- `fix/ARG-009-fragment-protocol-metadata`: commits contenidos en main.
- `fix/ARG-010-engine-capture-lifetime`: 13 commits exclusivos de una versión anterior de ARG-010; implementación y test actuales de PR #11 están en main.
- `fix/ARG-012-json-capture-output`: commits contenidos en main.
- `fix/ARG-016-ignore-root-dist`: commits contenidos en main.
- `work/argos-v2-foundation`: 22 rutas representadas en main; contenido histórico sustituido por versiones actuales.

**Resultado:** las siete ramas están listas para eliminarse sin perder contenido vigente. La eliminación física NO está ejecutada: las herramientas GitHub disponibles en esta sesión no exponen una operación para borrar refs. No afirmar que las ramas ya fueron eliminadas.

## Regla permanente

Toda nueva modificación debe apuntar explícitamente a `main`. No crear ramas paralelas ni PRs de trabajo. Antes de incorporar una referencia histórica, comparar contenido y conservar únicamente lo nuevo y vigente.
