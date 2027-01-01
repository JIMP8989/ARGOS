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

Toda nueva modificación debe apuntar explícitamente a `main`. Antes de cualquier incorporación desde otra referencia, comparar contenido y conservar únicamente información nueva que no exista ya en `main`.
