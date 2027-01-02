# Diseño e implementación del reensamblado IP

**Estado:** módulo implementado de forma aislada; integración en pipeline NOT IMPLEMENTED.

## 1. Alcance

Reensamblar payloads fragmentados IPv4/IPv6 bajo límites de memoria, fragmentos, contextos y tiempo. No reconstruye la cabecera IP original ni se conecta actualmente al decoder/engine.

## 2. Descriptor requerido

El adaptador decoder→reassembler debe transportar familia, direcciones, ID, protocolo/Next Header, offset en bytes, indicador More Fragments, payload y longitud validada. IPv6 debe preservar Fragment Header Next Header e identificación y gestionar la cadena de extensiones sin perder contexto.

## 3. Política de fragmentos

- Validar longitud, alineación, offset, overflow y tamaño final.
- Un fragmento final fija longitud; longitudes contradictorias invalidan contexto.
- Duplicados idénticos se pueden ignorar con contador.
- Overlap IPv6 obliga a descartar el datagrama conforme RFC 8200.
- Para IPv4, la política debe ser determinista, documentada y probada; no ocultar overlaps conflictivos.
- Contextos y bytes pendientes tienen caps globales y por datagrama.
- Expiración usa reloj monotónico.

## 4. Ownership

Al completar, el módulo transfiere un handle BufferPool al caller. El caller debe liberar exactamente una vez en éxito, error, cancelación y shutdown. No conservar punteros prestados del callback.

## 5. Pruebas requeridas

Orden, fuera de orden, duplicados, overlaps parciales/totales, longitud final contradictoria, overflow, timeout, regresión de reloj, agotamiento de contexto/memoria, IPv4/IPv6, lease y destrucción. La integración E2E debe decodificar fragmentos reales, reensamblar, volver a decodificar el datagrama y comprobar release.

## 6. Criterio de aceptación

No marcar integrado hasta que decoder adapter, ownership, expiración, handoff a transporte y pruebas E2E estén implementados. El estado actual es módulo aislado, no reensamblado IP de extremo a extremo.

## 7. Referencias

- [RFC 791 IPv4](https://www.rfc-editor.org/rfc/rfc791)
- [RFC 8200 IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 8900 Fragmentation Considered Fragile](https://www.rfc-editor.org/rfc/rfc8900)
