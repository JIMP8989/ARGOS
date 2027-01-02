# Política de seguridad de ARGOS

## Reporte de vulnerabilidades

Reportar vulnerabilidades de forma privada mediante GitHub Security Advisories. No publicar muestras explotables, credenciales, payloads capturados ni instrucciones de ataque. Incluir commit afectado, plataforma, condiciones de reproducción y evidencia saneada.

## Modelo de amenazas

ARGOS procesa tramas de capa de enlace y datos de protocolos no confiables. Amenazas: paquetes truncados/malformados, patrones adversarios de fragmentos/segmentos, agotamiento de recursos, discrepancias entre parsers, defectos de lifetime, privilegios indebidos, exposición de API local, fuga de telemetría sensible y dependencias de build comprometidas.

ARGOS es una base de ingeniería, no un IDS/IPS certificado ni un appliance de seguridad de producción. No usarlo como único control de enforcement o respuesta a incidentes.

## Controles obligatorios

### Entrada no confiable y memoria
- Validar longitudes, offsets, conteos, punteros, tamaño de estructuras y operaciones enteras antes de acceder, copiar o reservar.
- Acotar paquetes, extensiones IPv6, fragmentos, contextos, intervalos, flujos TCP, bytes de stream, parsers, colas, clientes, almacenamiento y tiempo.
- Rechazar framing ambiguo/malformado; no normalizar conflictos silenciosamente.
- Definir ownership explícito. Los punteros del ring son prestados durante callback; trabajo asíncrono requiere copia propia acotada.
- Detener y unir workers antes de desmontar rings o liberar handles.
- Mantener parsing Rust seguro; limitar unsafe FFI y validar argumentos.
- Ejecutar ASan/UBSan y TSan en configuraciones separadas y conservar logs.

### Privilegios y drivers
- Captura Linux suele requerir root o `CAP_NET_RAW`; nunca elevar privilegios sin aviso.
- NDISAPI Windows requiere SDK/import library externo y WinpkFilter instalado por separado. No instalar, empaquetar ni redistribuir driver silenciosamente.
- Captura macOS no está soportada actualmente.
- Interfaz, dirección y modo promiscuo deben ser explícitos. Inicializar ring no prueba integridad ni ausencia de pérdidas.

### Datos
- No registrar payloads, cuerpos HTTP, cookies, cabeceras de autorización, credenciales, secretos TLS ni datos personales por defecto.
- Guardar solo metadatos necesarios. Captura/exportación de payload debe ser explícita, controlada, acotada y con retención definida.
- Redactar secretos en errores/diagnósticos; no volcar buffers crudos en logs CI.
- UTC para timestamps de eventos; reloj monotónico para expiración.

### API y red
- API futura ligada a loopback por defecto.
- Acceso remoto requiere autenticación, autorización, política TLS y threat model documentado.
- Validar tamaños, paginación, filtros y rate limits.
- WebSocket necesita colas acotadas y manejo de consumidores lentos.
- CORS no es autenticación.
- No exponer control del engine ni datos capturados mediante endpoint sin autenticación.

### Build y cadena de suministro
- Fijar/revisar dependencias y lockfiles; auditar licencias y vulnerabilidades.
- CI con mínimo privilegio; no exponer tokens de escritura a código PR no confiable.
- Generar SBOM, hashes y provenance antes de release; firmar solo con gestión de claves definida.
- No incluir secretos en fuente, fixtures, logs o documentación.

## Limitaciones actuales de seguridad

IP reassembly es módulo aislado; TCP reassembly y Flow Manager no implementados. Parsers son packet-level. HTTP solo cabeceras; DNS primera pregunta; TLS SNI desde ClientHello completo en un único registro/payload. No existe descifrado TLS. Linux no tiene garantía aceptada de line-rate/drop; Windows NDISAPI no validado. Studio usa fixtures. REST, WebSocket, almacenamiento, PCAP/PCAPNG, SBOM y release firmado no implementados.

## Seguridad de la expansión Wi-Fi/Bluetooth/Web

- Capturar solo redes, dispositivos y sistemas propios o con autorización explícita.
- No intentar descifrar WPA2/WPA3 ni eludir autenticación.
- Captura Bluetooth host-side no equivale a OTA; identificar la fuente.
- TLS interception requiere consentimiento y configuración explícita del cliente. No instalar CA raíz ni proxy sin confirmación.
- Redactar MAC, UUID, cookies, tokens, credenciales y datos personales.
- Payload desactivado por defecto; cuotas y retención obligatorias.

## Gates de validación

1. Fuzz y corpus de regresión para parsers.
2. Sanitizers y pruebas lifecycle/race.
3. Caps de recursos ante fragmentos, flujos, colas y clientes lentos.
4. Autorización API, loopback y casos negativos.
5. Redacción de secretos y retención.
6. Auditoría de dependencias/licencias, SBOM, hashes y provenance.
7. Validación física por plataforma/driver y limitaciones publicadas.

## Referencias

- [RFC 8200 IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 9293 TCP](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8900 Fragmentation Considered Fragile](https://www.rfc-editor.org/rfc/rfc8900)
- [Linux PACKET_MMAP](https://docs.kernel.org/networking/packet_mmap.html)
- [Microsoft NDIS filter driver installation](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation)

## Estado de validación

CI #277 sobre main observado completó 8/8. ASan/UBSan/TSan y fuzz smoke tienen runs dedicados PASS; no se acredita fuzz sostenido ni soak local HP OMEN. No hay aceptación de captura física, NDISAPI, autorización API ni release. ARGOS sigue siendo base de ingeniería, no appliance de producción.
