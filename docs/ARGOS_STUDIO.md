# ARGOS Studio — UX, UI and integration contract

**Audited source:** `main@9b5f37abaca27f271d8e00cabd2d740710052e3a`.

## 1. Product role

ARGOS Studio is the human-facing observability and control surface. It is not a packet editor, IDS/IPS, MITM proxy or Wireshark clone. Studio communicates with the .NET control plane over an explicit API; it must not call the native C ABI directly.

## 2. Current implementation

Technology in `argos-studio/package.json`: React 18, TypeScript, Vite 6, Tailwind CSS, Recharts 2.x, TanStack Query, TanStack Virtual, Zustand, cmdk, Framer Motion, Sonner and Lucide.

Source observations:
- `src/App.tsx` imports `demoTelemetry`, `demoFlows`, `demoEvents`, `protocolShare` and `trafficSeries` from `src/lib/mock.ts`.
- KPI cards, charts, flow table and event feed are rendered from deterministic demo fixtures.
- `src/lib/api.ts` reads `VITE_ARGOS_API_URL` and checks only `GET /health` with a 2.5-second timeout.
- A successful health check proves only that the configured endpoint answered; it does not prove capture is running or that dashboard data is live.
- No REST flow/event API or WebSocket stream is implemented by the current .NET CLI.
- The UI virtualizes the currently supplied flow array; it does not establish backend cursor pagination or a 10k/100k live-flow performance claim.

Therefore current Studio state is **DEMO / SIMULATED**, not live monitoring.

## 3. Existing UX surface

The source includes:
- overview dashboard, traffic chart, protocol mix, KPI cards and event feed;
- flow search/filter and inspector;
- HTTP, TLS and DNS landing surfaces;
- settings/API connectivity probe;
- responsive sidebar/mobile navigation;
- command palette (Ctrl/Cmd+K, Escape, slash shortcut);
- grouped navigation keyboard shortcuts;
- focus-visible and reduced-motion styling;
- Sonner feedback and loading state for API health probe.

These UI elements are not proof that the corresponding backend capability exists. Protocol landing pages and dashboard visualizations remain illustrative until connected to real event DTOs.

## 4. Design system and accessibility

- Dark, low-glare surfaces with clear contrast and restrained accent use.
- Inter/system sans for interface text; monospace for addresses, IDs and counters.
- Tabular numeric alignment for telemetry.
- Semantic state labels; color is never the only status signal.
- Keyboard navigation and visible focus.
- Respect `prefers-reduced-motion`.
- Responsive behavior at narrow widths; tables provide usable overflow or alternate layouts.
- Every async view has loading, empty, error, offline and stale states.
- All interactive controls have accessible names and keyboard operation.
- Avoid excessive motion, decorative noise and misleading live badges.

## 5. Required demo/live separation

Maintain two explicit modes:
- **Demo:** fixture data, persistent visible DEMO label, deterministic timestamps/values, no implication of actual packet capture.
- **Live:** only after backend API/session/event contracts are implemented and verified. Show capture state, selected interface, session ID, last update, source provenance, drops, stale/disconnected state and reassembly quality.

Never silently fall back from live to demo. If live API disconnects, show offline/stale state and preserve the fact that values are no longer current.

## 6. Proposed backend contract (not implemented)

Do not ship client code against assumed routes. The first producer/consumer PR must agree and contract-test:
- `GET /health`: liveness/readiness semantics, engine version, ABI version and backend status.
- `GET /api/v1/interfaces`: stable interface IDs, display name, capabilities and permission status.
- `POST /api/v1/sessions`: validated capture config; returns opaque session ID.
- `GET /api/v1/sessions/{id}`: lifecycle, selected interface, start time and counters.
- `POST /api/v1/sessions/{id}/stop`: idempotent cancellation/stop.
- `GET /api/v1/flows`: bounded filters, cursor pagination and maximum page size.
- `GET /api/v1/events`: bounded history/cursor.
- `WS /api/v1/events`: versioned event envelopes, sequence/gap markers, backpressure and reconnect semantics.

All routes above are design candidates, not current API endpoints. Bind loopback by default; remote exposure requires authentication/authorization, TLS and rate limits.

## 7. UI data architecture

Recommended only after DTOs are defined:
- typed API client with request timeout, cancellation and schema validation;
- session store for lifecycle and selected interface;
- flow store with server cursor pagination and bounded cache;
- event stream store with sequence tracking, reconnect and explicit gaps;
- query cache invalidation after session start/stop;
- no duplicated source of truth between REST snapshots and WS deltas;
- export cancellation and progress states;
- user-facing distinction between capture drops, parser rejects and UI event gaps.

## 8. Performance and dependency work

Do not upgrade Recharts or restructure Vite solely to silence a warning. Inspect lockfile, API compatibility and actual bundle composition first. Use dynamic import for route-level code only where measured bundle analysis justifies it. The package currently declares Recharts `^2.15.0`; previous notes recorded a 2.15.4 resolution and a 919.10 kB chunk, but those historical build metrics were not recalculated in this audit.

Acceptance for scale requires measured dataset size, browser, device, pagination strategy, render latency, memory and dropped UI events. Virtualizing a demo array is not a live throughput benchmark.

## 9. Studio acceptance checklist

- [ ] Demo mode permanently and clearly labelled.
- [ ] Live mode cannot display fixture data as capture data.
- [ ] Loading, empty, error, offline, stale and permission-denied states.
- [ ] Session lifecycle: create, active, stop, failed, reconnect.
- [ ] Interface selection and capture capability disclosure.
- [ ] Flow cursor pagination and server-side filters.
- [ ] Event stream sequence/gap handling and slow-client behavior.
- [ ] Keyboard and screen-reader support.
- [ ] Reduced motion and responsive layouts.
- [ ] E2E tests against a real local control-plane instance.
- [ ] Bundle analysis and performance tests with stated device/browser.

## Current beta gate — 2027-01-02

Studio remains DEMO / SIMULATED. CI #253 proves dependency install and build/type-check only, not backend connectivity. .NET has no session API or WebSocket. Live mode is blocked until versioned DTO/API/session lifecycle, bounded event stream, sequence/gap handling, reconnect, no mock fallback and E2E with a real local engine are implemented. See [current status](CURRENT_STATUS_AND_PROGRESS.md).
