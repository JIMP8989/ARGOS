# ARGOS security policy

## Reporting

Report suspected vulnerabilities privately through GitHub Security Advisories. Do not publish exploitable packet samples, credentials, captured payloads or attack instructions in public issues. Include affected commit, platform, reproduction conditions and sanitized evidence.

## Threat model

ARGOS processes untrusted link-layer frames and network protocol data. Relevant threats include malformed/truncated packets, adversarial fragment and TCP segment patterns, resource exhaustion, parser differentials, memory-lifetime defects, privilege misuse, local API exposure, sensitive telemetry leakage and compromised build dependencies.

ARGOS is currently an engineering foundation, not a certified IDS/IPS or a production security appliance. Do not rely on it as the sole enforcement or incident-response control.

## Mandatory engineering controls

### Untrusted input and memory
- Validate every length, offset, count, pointer, struct size and integer operation before dereference, copy or allocation.
- Bound packet sizes, IPv6 extension traversal, fragments, contexts, intervals, TCP flows, stream bytes, parser loops, queues, clients, storage and execution time.
- Reject malformed and ambiguous framing; do not silently normalize conflicting input.
- Use explicit ownership. Capture ring pointers are borrowed only during callback execution; async work requires bounded owned copies.
- Stop and join workers before unmapping rings or releasing handles.
- Keep Rust parsing safe; confine unsafe code to narrow FFI pointer/slice conversion and validate all caller-controlled arguments.
- Run ASan/UBSan and TSan as separate supported configurations; retain sanitizer logs.

### Capture privileges and platform drivers
- Linux live capture normally requires root or `CAP_NET_RAW`. Never elevate silently; explain the privilege and scope.
- Windows NDISAPI requires an external SDK/import library and separately installed WinpkFilter driver. Do not silently install, bundle or redistribute the driver; review signing, licensing, version and removal policy.
- macOS capture is unsupported in the current repository.
- Capture interface, direction and promiscuous behavior must be explicit. A successful ring initialization is not proof of packet completeness or zero loss.

### Data handling
- Do not log packet payloads, HTTP bodies, cookies, authorization headers, credentials, TLS secrets or personal data by default.
- Store metadata only when required. Payload recording/export must be explicit, access-controlled, bounded, documented and retention-limited.
- Redact secrets in errors and diagnostics. Avoid dumping raw packet buffers in CI logs.
- Use UTC for event timestamps and monotonic clocks for timeouts/expiry.

### Network/API surface
- A future control-plane API must bind to loopback by default.
- Remote access requires explicit authentication, authorization, TLS policy and documented threat model.
- Validate request sizes, pagination, filters and rate limits.
- WebSocket/event consumers require bounded queues and slow-consumer handling.
- CORS must not be treated as authentication.
- Never expose engine control or captured data through an unauthenticated endpoint.

### Build and supply chain
- Pin/review dependencies and lockfiles; audit licenses and known vulnerabilities.
- CI permissions should be least-privilege. Do not expose repository write tokens to untrusted PR code.
- Generate SBOM, artifact hashes and provenance before release; sign release artifacts only after key management is established.
- No secrets in source, fixtures, logs or documentation.

## Current security limitations

- IP reassembly is a bounded standalone component, not integrated into the packet pipeline. Its overlap policy is conservative; IPv6 overlaps discard the context, and only exact byte-identical IPv4 duplicates are ignored.
- TCP reassembly and Flow Manager are not implemented. Protocol parsing is packet/payload-level and can miss segmented messages.
- HTTP parses request headers only; DNS returns the first question; TLS extracts SNI from a complete single-record ClientHello. TLS decryption is not implemented.
- Linux capture has no accepted hardware/line-rate/drop guarantee. Ring metadata fault injection and real-device stress remain required.
- Windows capture source is optional and not validated with a pinned SDK/driver/host.
- Studio is driven by demo fixtures; it is not a live network monitor.
- REST, WebSocket, storage, PCAP/PCAPNG, SBOM and signed release packaging are not implemented.

## Security validation gates

Before production claims:
1. Add parser fuzz targets and retain a regression corpus.
2. Run sanitizers on supported runners and test lifecycle/race paths.
3. Test resource caps with adversarial fragments, flows, queue pressure and slow consumers.
4. Validate API authorization, loopback defaults and negative cases.
5. Test secret redaction and retention behavior.
6. Produce dependency/license audit, SBOM, hashes and signed provenance.
7. Conduct platform-specific capture/driver validation and document limitations.

## References

- [RFC 8200 — IPv6](https://www.rfc-editor.org/rfc/rfc8200)
- [RFC 9293 — Transmission Control Protocol](https://www.rfc-editor.org/rfc/rfc9293)
- [RFC 8900 — IP Fragmentation Considered Fragile](https://www.rfc-editor.org/rfc/rfc8900)
- [Linux PACKET_MMAP documentation](https://docs.kernel.org/networking/packet_mmap.html)
- [Microsoft NDIS filter driver installation](https://learn.microsoft.com/windows-hardware/drivers/network/ndis-filter-driver-installation)

## Current validation status — 2027-01-02

CI #253 passed eight configured jobs, but no sanitizer/fuzz campaign, physical NIC stress, NDISAPI driver validation, API authorization test or release attestation is evidenced. ARGOS remains an engineering foundation, not a certified IDS/IPS or production appliance. Do not expose remote API endpoints until loopback defaults, authentication/authorization, rate limits and bounded WebSocket queues are tested. See [current status](docs/CURRENT_STATUS_AND_PROGRESS.md) and [local/beta plan](docs/LOCAL_BETA_VALIDATION_PLAN.md).
