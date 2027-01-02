# Consolidación de main — registro histórico y estado actual

## 1. Propósito

Registrar la reconciliación de ramas, PR, Ruleset y CI sin convertir snapshots históricos en estado actual. La única rama canónica de integración es `main`.

## 2. Estado observado en esta revisión

- Main: `923337f9428cdf5681f09e12aebcec66332ba2ca`.
- Último CI push observado: run #277 (ID 53251519130), completed/success, 8/8.
- PR abiertos en el momento de consulta: ninguno.
- Ruleset Protect main ID 31068232; la lectura de configuración no equivale a prueba funcional de rechazo de push.
- Rama documental de esta tarea: `docs/argos-documentacion-espanol-expansion-wifi-bluetooth-web`, creada desde main. Es temporal y no canónica.

## 3. Evidencia CI

Run #277 valida los ocho contextos configurados en el workflow principal sobre el SHA indicado. Acredita únicamente los comandos y targets ejecutados. No acredita captura física, NDISAPI, pérdida cero, rendimiento, fuzz sostenido, instalación release ni aceptación de producto.

## 4. Registro histórico

Las referencias a SHA anteriores, PR #13–#24 y runs #246–#276 se conservan como historia de cambios. No reemplazan el estado vigente. Las ramas obsoletas citadas en versiones anteriores no deben declararse eliminadas sin evidencia de operación de borrado.

## 5. Madurez técnica

Linux capture tiene implementación fuente/CI, pendiente de aceptación física. IP reassembly está aislado. TCP/Flow Manager no implementados. Parsers Rust son packet-level. .NET es CLI. Studio usa DEMO fixtures. Wi-Fi/Bluetooth/Web son diseño. Fuzz smoke y sanitizers tienen evidencia CI, pero fuzz sostenido y soak local no están completados.

Ver [estado actual](CURRENT_STATUS_AND_PROGRESS.md) y [catálogo addendum](IMPLEMENTATION_CATALOG_CURRENT_ADDENDUM.md).
