# Diseño del subsistema Web Sniffer

**Estado:** DISEÑO. **Implementación integrada en ARGOS:** NOT IMPLEMENTED.  
**Dependencia:** hito 9 de `DEVELOPMENT_ROADMAP.md`.

## 1. Objetivo y fuentes

Unificar metadatos web de forma local sin presentar captura cifrada como contenido descifrado.

| Fuente | Qué puede aportar | Límite |
|---|---|---|
| Npcap | Paquetes de interfaces compatibles, Ethernet/TCP/UDP/loopback según configuración | No descifra TLS ni garantiza visibilidad de todo el tráfico |
| mitmproxy/Fiddler | HTTP y HTTPS cuando el cliente usa explícitamente el proxy y confía en su CA | Interceptación TLS autorizada; algunos clientes fijan certificados o no usan proxy |
| Chrome DevTools Protocol | Solicitudes/respuestas del navegador instrumentado y metadatos de red | Solo el navegador/contexto instrumentado; requiere proteger puerto/perfil |
| Windows DNS Client Events | Consultas DNS expuestas por eventos del sistema | No cubre necesariamente DoH, caché, resolvers externos ni todos los clientes |
| Analizador de ARGOS | SNI de ClientHello completo y primera pregunta DNS en su estado actual | Packet-level, sin reconstrucción TCP; alcance limitado |

## 2. Metadatos sin descifrado

Según protocolo, punto de captura y visibilidad:
- IP origen/destino, puertos, transporte, tamaños y timestamps.
- Hostnames derivados de DNS visible.
- TLS ClientHello SNI cuando no está oculto y el mensaje está completo; ECH puede ocultarlo.
- Versión TLS, ALPN, cipher suites y certificados solo cuando el punto de observación y el flujo permiten extraerlos.
- JA3/huellas solo si se implementa y especifica exactamente el algoritmo/entrada; no usarlo como identidad fiable.

No se debe prometer que certificado, SNI o ALPN siempre serán visibles. TLS 1.3 cifra gran parte del handshake posterior al ServerHello.

## 3. Contenido HTTP con descifrado autorizado

mitmproxy/Fiddler pueden exponer método, ruta, cabeceras, estado y cuerpo cuando el cliente confía en la CA del proxy y el tráfico pasa por él. CDP puede exponer eventos del navegador instrumentado sin instalar una CA raíz para el flujo observado por ese navegador.

El cuerpo HTTP puede contener contraseñas, tokens, cookies, información financiera, datos médicos y contenido privado. ARGOS debe desactivar la captura de cuerpos por defecto, redactar cabeceras sensibles, limitar tamaño/retención y exigir habilitación consciente por sesión. Nunca instalar CA raíz ni configurar proxy de forma silenciosa.

## 4. HTTP/3 y QUIC

HTTP/3 opera sobre QUIC/UDP (habitualmente puerto 443). No se debe tratar como HTTP/2 sobre TCP ni asumir que un proxy HTTP clásico observa el contenido. Requiere soporte QUIC específico, instrumentación del navegador o terminación/proxy compatible. Hasta que exista parser/flujo QUIC verificado, registrar solo metadatos visibles y estado `UNSUPPORTED/PARTIAL`.

## 5. Arquitectura

- Captura Npcap como fuente de paquetes.
- Eventos DNS del SO como fuente independiente.
- CDP para navegador explícitamente instrumentado.
- Proxy autorizado como fuente HTTP(S) descifrada.
- Correlación por sesión, flujo, tiempo y procedencia; no unir eventos ambiguos.
- Distinguir `ENCRYPTED_METADATA`, `DECRYPTED_AUTHORIZED`, `BROWSER_INSTRUMENTED` y `SIMULATED`.
- No almacenar cuerpos ni secretos de manera predeterminada.

## 6. Criterios de aceptación

1. Detectar backend y estado de cada fuente; no confundir endpoint /health con tráfico capturado.
2. HTTP: parsear framing y límites; manejar Content-Length/Transfer-Encoding ambiguos de forma segura.
3. TLS: pruebas de ClientHello segmentado tras TCP reassembly, SNI ausente/ECH y extensiones inválidas.
4. DNS: UDP/TCP y fuentes del SO con procedencia y cobertura declaradas.
5. HTTPS: prueba con cliente de laboratorio que confía voluntariamente en CA; comprobar redacción y desinstalación/revocación.
6. CDP: limitar puerto/perfil, autenticar acceso local y cerrar sesión correctamente.
7. QUIC: no marcar contenido HTTP/3 como inspeccionado sin implementación y pruebas específicas.
8. Medir drops, límites de cuerpos, retención, consumo y backpressure.
9. Validar que live UI no usa fixtures.

## 7. Referencias

- Npcap: https://npcap.com/guide/
- Wireshark: https://www.wireshark.org/docs/
- mitmproxy certificados: https://docs.mitmproxy.org/stable/concepts/certificates/
- Chrome DevTools Protocol: https://chromedevtools.github.io/devtools-protocol/
- RFC 9110 HTTP Semantics: https://www.rfc-editor.org/rfc/rfc9110
- RFC 8446 TLS 1.3: https://www.rfc-editor.org/rfc/rfc8446
- RFC 9000 QUIC: https://www.rfc-editor.org/rfc/rfc9000
- RFC 9114 HTTP/3: https://www.rfc-editor.org/rfc/rfc9114
