# ARGOS Studio — UX, UI and integration contract

## Product role

ARGOS Studio is the human-facing observability surface. It is not a packet editor, IDS/IPS, MITM proxy or Wireshark clone. The native data plane remains isolated from C#; Studio communicates only with the .NET control plane. The control plane alone owns the versioned C ABI boundary.

## Design system

- Dark, low-glare interface with explicit surface hierarchy and restrained cyan accent.
- Inter for interface typography; DM Mono for addresses, counters, IDs and protocol metadata.
- Numeric telemetry uses tabular alignment; protocol and state labels use consistent semantic colors.
- Responsive sidebar collapses to a mobile drawer; tables scroll horizontally on narrow viewports.
- Keyboard command search: Ctrl/Cmd+K; Escape closes it.
- Focus-visible outlines and reduced-motion support are included.
- Demo records are visibly labelled. Never interpret them as capture output or performance evidence.

## Current pages

- Overview: illustrative throughput chart, protocol mix, KPI cards, sample flows and activity feed.
- Network flows: searchable sample records, protocol filter and a detail inspector.
- HTTP, TLS, DNS: protocol landing surfaces; no live event stream is claimed.
- Settings: API connection probe and explicit integration status.

## Control-plane integration — proposed, not implemented

The current .NET application is a CLI. The following endpoints are a design contract for a future control-plane host, not existing routes:

| Endpoint | Purpose | Required behavior |
|---|---|---|
| GET /health | Readiness | Return app version, ABI version, engine availability and capture backend capability. |
| GET /v1/interfaces | Interface inventory | Stable interface IDs; report backend and permission status. |
| POST /v1/capture/sessions | Capture lifecycle | Validate interface/options, return session ID; enforce one explicit owner and bounded resource limits. |
| DELETE /v1/capture/sessions/{id} | Stop capture | Idempotent stop; return final counters and stop reason. |
| GET /v1/flows | Flow query | Cursor pagination, stable IDs, bounded page size and server-side filters. |
| GET /v1/events | Historical events | Cursor pagination and schema version. |
| WS /v1/stream | Live events | Versioned envelopes, sequence/cursor, heartbeat, bounded queues, backpressure and reconnect semantics. |
| GET /metrics | Prometheus | Only publish metrics actually measured by the engine/control plane. |

### Event envelope

Every stream event should carry `schema_version`, `event_id`, `observed_at`, `session_id`, `event_type` and a typed `data` object. Include capture provenance (interface, direction, timestamp quality) and parser status. Avoid raw payload export by default. Never put secrets or decrypted content into logs.

### Safety and operational requirements

- Bind to loopback by default. Remote access requires explicit opt-in, authentication, TLS and authorization.
- Validate request sizes, filter complexity, page sizes and session resource limits.
- Never expose a generic native function invocation endpoint.
- Use cancellation and bounded channels; slow clients must not stall packet capture.
- Surface stale/disconnected/error states distinctly from zero traffic.
- API version and ABI version are separate contracts. Breaking API changes require a new API major; ABI changes follow the native ABI policy.
- UI target metrics must be computed from measured timestamps and exported with units and provenance. The dashboard must not synthesize missing measurements.

## Acceptance gates before live mode

1. .NET host exposes and tests the versioned REST/stream contract.
2. Integration tests cover startup, permissions, session lifecycle, reconnect, cancellation, slow consumers and malformed requests.
3. Flow/event schemas are generated or contract-tested against the native ABI and Rust parser outputs.
4. Live UI replaces mock providers only after the API is available; demo mode remains a deliberate offline option.
5. Table virtualization, server-side cursor pagination and load tests are completed before 10k-flow support is claimed.

## UI implementation increment — main

The following interaction-layer work is implemented in the Studio source:

- Command palette uses `cmdk`, with page navigation and CSV/API actions; Ctrl/Cmd+K opens it and Escape closes it.
- Grouped navigation shortcuts: `G` then `D` (overview), `G` then `F` (flows), `G` then `H` (HTTP), `G` then `T` (TLS), `G` then `N` (DNS), and `G` then `S` (settings). `/` opens the command palette.
- Flow rows use TanStack Virtual with a fixed estimated row height and overscan. This virtualizes the currently supplied dataset; it is not a benchmark or proof of 100k-row performance. Server cursor pagination and load testing remain required.
- Flow list hover/focus toggles a paused UI state. Since the present source is demo data and there is no WebSocket source, this is not a live-stream pause/resume implementation.
- Inspector entry/exit uses Framer Motion spring transitions.
- Sonner is mounted globally; API connection checks provide success/error feedback and a skeleton loading indicator.
- Added a subtle 32px grid background, JetBrains Mono for numeric/technical data, semantic motion primitives and reduced-motion handling.
- Dark mode remains the fixed native theme in this increment. A light theme and user theme switching are not implemented; chart CSS tokens are defined for future theme adaptation.

### Status boundary

These UI changes do not implement the .NET REST host, WebSocket stream, capture lifecycle, Prometheus exporter, live protocol data, or production authentication. The existing demo data remains explicitly labelled. No claim of 100k-row, 1 Gbps, p99 latency, or memory performance is made without a reproducible benchmark.
