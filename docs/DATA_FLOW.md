# ARGOS — Flujo de datos y límites entre componentes

## Camino objetivo

```text
NIC
 └─ C11 capture adapter
     └─ callback (bytes prestados, vida limitada al callback)
         └─ bounded ingress queue + owned copy
             └─ C++ Ethernet/VLAN/IP decoder
                 ├─ IPv4/IPv6 fragment adapter
                 │   └─ IP reassembler (payload IP; no reconstruye headers)
                 └─ transport decoder
                     ├─ TCP segment → FlowManager → TCP reassembler
                     │   └─ ordered byte stream → Rust protocol registry
                     ├─ UDP datagram → Rust UDP/DNS dispatch
                     └─ ICMP/ICMPv6 classifier
                         └─ normalized events/counters
                             └─ versioned C ABI / .NET host
                                 ├─ REST (query/control)
                                 ├─ WebSocket (bounded event stream)
                                 ├─ SQLite event store
                                 ├─ JSONL / Prometheus
                                 └─ ARGOS Studio
```

## Estado real frente a objetivo

| Tramo | Estado |
|---|---|
| NIC → Linux capture | Implemented, pruebas de hardware/carga pendientes |
| Capture callback ownership | Contrato documentado; consumers async deben copiar |
| C++ L2-L4 decode | Partial; no consume reassembled IP |
| IP reassembly | Implemented aislado; no adapter conectado |
| TCP reassembly | Planned |
| Flow manager | Planned |
| Rust HTTP/DNS/TLS | Partial; hoy reciben paquetes, no streams TCP reconstruidos |
| ABI pública | Implemented; no expone todavía flows/events/sessions |
| .NET | CLI/PInvoke básico |
| REST/WebSocket | Planned |
| Storage/export | Planned |
| Studio | UI con mocks; conexión real pendiente |

## Reglas de ownership

- La memoria de captura es prestada. No almacenar punteros del callback.
- Los bloques BufferPool se identifican por `BufferHandle`; solo el propietario actual puede liberarlos.
- Una entrega a otro hilo requiere transferencia explícita o copia y una cola de capacidad finita.
- Los eventos son DTOs con valores propios, no vistas a buffers del paquete.
- El stream TCP es una vista ordenada sobre bytes retenidos por el reassembler; su lifetime debe estar limitado al callback o al handle de lease acordado.

## Seguridad y privacidad

- El payload es entrada hostil: longitudes, offsets, contadores y aritmética deben validarse antes de leer o reservar.
- El parser nunca debe leer fuera de la longitud capturada.
- Los límites de contexto, fragmentos, stream, colas, clientes y disco deben tener defaults finitos.
- No persistir cuerpos HTTP, cookies, credenciales ni payload arbitrario por defecto.
- API escucha en loopback por defecto; acceso remoto requiere autenticación/autorización explícita.
- WebSocket y EventService aplican backpressure y desconexión de consumidores lentos.

## Contrato temporal

- Timeout/reassembly/eviction usan tiempo monotónico en nanosegundos o milisegundos, con unidad declarada en cada API.
- `observed_at` y tiempos visibles son UTC.
- No calcular duraciones restando timestamps UTC del sistema.

## Contrato de eventos objetivo

Cada evento transportado debe contener:
- `schema_version`: versión entera.
- `event_id`: identificador monotónico dentro de la sesión o UUID documentado.
- `observed_at`: UTC ISO-8601.
- `session_id`: identificador de sesión.
- `event_type`: enum/string versionado.
- `data`: DTO específico por tipo, nunca un mapa arbitrario sin límites.

La definición concreta del DTO se hará junto con el primer productor y sus pruebas de contrato; no se inventa un esquema de `data` antes de tener los tipos reales.
