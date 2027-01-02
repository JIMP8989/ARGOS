# ARGOS Studio — contrato UX, UI e integración

## 1. Función del producto

ARGOS Studio es la superficie de control y observabilidad para personas usuarias. No es editor de paquetes, IDS/IPS, proxy MITM ni clon de Wireshark. Se comunica con el control plane .NET mediante una API explícita; nunca llama directamente a la ABI nativa.

## 2. Implementación actual

Tecnología: React 18, TypeScript, Vite 6, Tailwind CSS, Recharts 2.x, TanStack Query/Virtual, Zustand, cmdk, Framer Motion, Sonner y Lucide.

- `src/App.tsx` importa `demoTelemetry`, `demoFlows`, `demoEvents`, `protocolShare` y `trafficSeries` desde `src/lib/mock.ts`.
- KPI, gráficos, tabla de flujos y feed de eventos usan fixtures deterministas.
- `src/lib/api.ts` lee `VITE_ARGOS_API_URL` y comprueba solo `GET /health` con timeout de 2,5 s.
- El CLI .NET no implementa API REST de flujos/eventos ni WebSocket.
- La virtualización de una lista demo no prueba paginación backend ni rendimiento de 10k/100k flujos.

Estado actual: **DEMO / SIMULATED**, no monitorización en vivo.

## 3. Superficie UX existente

Incluye dashboard, gráfico de tráfico, mezcla de protocolos, KPI, feed de eventos, búsqueda/filtro de flows, inspector, superficies HTTP/TLS/DNS, configuración y probe de API, navegación adaptable, command palette, atajos de teclado, focus-visible, reduced motion, feedback Sonner y estado de carga del health probe.

Estos elementos no prueban que exista backend para cada capacidad. Las páginas de protocolos y visualizaciones son ilustrativas hasta conectarse a DTOs reales.

## 4. Sistema visual y accesibilidad

- Superficies oscuras de bajo deslumbramiento y contraste claro.
- Tipografía sans para interfaz; monoespaciada para direcciones, IDs y contadores.
- Números tabulares para telemetría.
- El color nunca es el único indicador de estado.
- Navegación por teclado y foco visible.
- Respetar `prefers-reduced-motion`.
- Adaptación a pantallas estrechas; tablas con overflow usable o layout alternativo.
- Cada vista asíncrona requiere estados carga, vacío, error, offline y stale.
- Controles con nombres accesibles y operación por teclado.

## 5. Separación DEMO/LIVE

- **DEMO:** fixtures, etiqueta DEMO persistente y valores deterministas; nunca sugerir captura real.
- **LIVE:** solo después de implementar y verificar contratos API/sesión/eventos. Mostrar estado de captura, interfaz, ID de sesión, última actualización, procedencia, drops y calidad de reensamblado.
- No hacer fallback silencioso de LIVE a DEMO. Si API cae, mostrar offline/stale.

## 6. Contrato backend propuesto — NO IMPLEMENTADO

Rutas candidatas, no endpoints actuales:
- `GET /health`: liveness/readiness, versión engine/ABI/backend.
- `GET /api/v1/interfaces`: IDs, nombre, capacidades y permisos.
- `POST /api/v1/sessions`: config validada; devuelve session ID opaco.
- `GET /api/v1/sessions/{id}`: lifecycle, interfaz, hora y contadores.
- `POST /api/v1/sessions/{id}/stop`: cancelación idempotente.
- `GET /api/v1/flows`: filtros acotados y cursor pagination.
- `GET /api/v1/events`: historial acotado/cursor.
- `WS /api/v1/events`: envelopes versionados, secuencias, gaps, backpressure y reconexión.

No escribir cliente contra rutas asumidas. Acordar y probar contrato con el productor. Loopback por defecto; acceso remoto requiere autenticación, autorización, TLS y rate limits.

## 7. Arquitectura de datos recomendada

Cliente API tipado con timeout/cancelación/validación; store de sesiones; flows con cursor y cache acotada; eventos con secuencia/gap/reconnect; invalidación de cache al iniciar/detener; una sola fuente de verdad entre snapshots REST y deltas WS; progreso/cancelación de exportación; separar drops de captura, rechazos parser y gaps UI.

## 8. Rendimiento y dependencias

No actualizar Recharts ni reestructurar Vite solo para silenciar warnings. Inspeccionar lockfile, compatibilidad y bundle. Lazy loading solo si análisis medido lo justifica. Métricas históricas de chunk no deben presentarse como re-medidas.

## 9. Gate de aceptación

- [ ] DEMO siempre identificable.
- [ ] LIVE nunca presenta fixtures como captura.
- [ ] Estados carga/vacío/error/offline/stale/permiso denegado.
- [ ] Ciclo de sesión crear/activa/detener/fallo/reconexión.
- [ ] Selección de interfaz y capacidades.
- [ ] Cursor pagination y filtros server-side.
- [ ] Secuencias/gaps/backpressure/reconnect.
- [ ] Teclado, lector de pantalla y reduced motion.
- [ ] E2E con control plane local real.
- [ ] Bundle/performance medidos en dispositivo y navegador identificados.

**Estado:** DEMO/SIMULATED. CI de Studio acredita instalación/typecheck/build, no conectividad live. API de sesiones y WebSocket no implementados.
