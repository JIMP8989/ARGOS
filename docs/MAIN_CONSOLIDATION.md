# ARGOS — Consolidación canónica en main

Fecha de auditoría: 2027-01-01

## Decisión de repositorio

`main` es la única rama canónica para desarrollo, integración, documentación y CI. Los cambios futuros deben publicarse directamente en `main`. No crear ramas de trabajo ni pull requests para el flujo ordinario.

## Auditoría comparativa

Se comparó `main` contra `work/argos-v2-foundation` mediante el comparador de GitHub y la lectura directa de los archivos relevantes.

- Resultado de comparación de refs: divergente, con 91 commits exclusivos reportados para la rama histórica y 15 para `main`. Este conteo describe historial de commits, no demuestra por sí solo contenido funcional ausente.
- Los archivos de implementación revisados fueron idénticos entre ambas referencias: `CMakeLists.txt`, `include/argos/argos_abi.h`, `src/core/argos_engine.cpp`, `rust/src/lib.rs`, `dotnet/Argos.Control/Program.cs`, `docs/ARCHITECTURE.md` y `tests/native/test_engine.cpp`.
- `README.md` de `main` contiene todas las líneas no vacías presentes en la versión de la rama histórica, además de la documentación de ARGOS Studio y su estado real de integración.
- `.github/workflows/ci.yml` de `main` contiene todas las líneas no vacías presentes en la versión histórica, además del job de compilación de Studio.

## Consolidación ARGOS (2027-01-01)

El propietario confirmó la integración en `main` de PR #2–#9, #11 y #12. PR #10 quedó cerrada sin merge y supersedida por #11. Los cambios incluyen:

- ARG-009, ARG-012, ARG-013 y ARG-016, además de la transparencia sobre NDISAPI.
- Scripts de verificación local Windows/Unix.
- Diseños documentales de TCP reassembly y modos de captura Linux; ambos siguen sin implementación.
- Protección del ciclo de vida engine/capture y test sintético de ARG-010; CMake/CTest NOT RUN.
- Estado de rectificación y estrategia de pruebas.

Los scripts locales se ajustan para bloquear CTest cuando falle configure/build y para bloquear el build de Studio cuando falle la instalación de dependencias. La CI sigue sin causa raíz identificada: los runs #226–#231 terminan FAILURE antes de ejecutar steps, con runner_id 0 en los jobs inspeccionados. No declarar PASS ni aceptación física.

## Resultado de contenido

En los archivos comparados no se identificó contenido textual exclusivo de la rama histórica que falte en `main`. Por tanto, no se realizó una fusión adicional ni se sobrescribieron archivos: el contenido funcional inspeccionado ya está consolidado en `main`, y las versiones actuales de README y CI en `main` son superset de las históricas.

## Estado de la rama histórica

La referencia remota `work/argos-v2-foundation` todavía existe. El conector GitHub utilizado para esta auditoría no expone una operación de borrado de referencias/ramas, por lo que su eliminación no se declara realizada. Su contenido no debe usarse como fuente canónica.

## Verificación y límites

- PASS: lectura de las dos referencias para los archivos enumerados.
- PASS: comparación de contenido de los siete archivos de implementación/documentación enumerados.
- PASS: comprobación de que las líneas no vacías del README y CI históricos están incluidas en las versiones de `main`.
- NOT RUN: compilación integral, pruebas automatizadas y validación de runtime.
- NOT DONE: eliminación de la rama remota histórica.

## Regla permanente

Toda nueva modificación debe apuntar explícitamente a `main`. No crear ramas paralelas ni PRs de trabajo. Antes de incorporar una referencia histórica, comparar su contenido y conservar solo información nueva que no exista en `main`.

## Limpieza de ramas — AUDITADA, LISTA PARA ELIMINAR

Las PRs #2–#9, #11 y #12 están MERGED; PR #10 está cerrada como supersedida. No hay PRs abiertas. Se inspeccionaron las siete refs remotas restantes frente a `main`:

- `fix/ARG-002-mark-windows-capture-unverified`: todos sus commits están contenidos en main.
- `fix/ARG-009-fragment-protocol-metadata`: todos sus commits están contenidos en main.
- `fix/ARG-012-json-capture-output`: todos sus commits están contenidos en main.
- `fix/ARG-016-ignore-root-dist`: todos sus commits están contenidos en main.
- `docs/ARG-013-align-capability-documentation`: sus dos commits exclusivos son documentación antigua; los documentos actuales de main los sustituyen.
- `fix/ARG-010-engine-capture-lifetime`: sus 13 commits exclusivos corresponden a una versión anterior de ARG-010; el guard y test actuales de PR #11 están en main. La rama conserva una versión antigua de `argos_engine_destroy` y una aserción de contadores obsoleta.
- `work/argos-v2-foundation`: sus 22 rutas existen en main; el contenido de la rama es una versión anterior, con documentación y aserciones reemplazadas por el estado actual. No se encontró archivo exclusivo de esa rama.

**Resultado:** las siete ramas restantes están listas para eliminarse sin perder contenido vigente del árbol de trabajo. La eliminación de refs NO está ejecutada: las herramientas GitHub disponibles en esta sesión no exponen borrar ramas. Las ramas de PR #7–#9, #11 y #12 ya no aparecen en el listado remoto.
