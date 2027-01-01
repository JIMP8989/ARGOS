# Security policy

Report vulnerabilities privately through GitHub Security Advisories; do not publish exploitable details in public issues.

## Engineering requirements

- Treat captured packets and all protocol fields as untrusted input.
- Bound lengths, allocations, queues, parser loops, fragment counts and flow-table entries.
- Keep capture privileges isolated to the capture adapter. Linux live capture requires CAP_NET_RAW or equivalent privilege; never silently elevate.
- The Linux TPACKET_V3 native-engine path parses mmap-backed packet bytes synchronously before returning the ring block to the kernel. Optional callbacks receive borrowed bytes and must not retain the pointer after callback return; asynchronous processing must copy into a bounded owned buffer.
- Stop and join capture workers before unmapping rings or releasing handles.
- Avoid unsafe Rust unless a reviewed FFI boundary requires it; current Rust parser crate forbids unsafe code.
- Do not log payloads, authentication headers, cookies, TLS secrets or credentials by default.
- Add regression tests for security-relevant parser and memory-lifetime fixes.
- Do not claim packet-loss guarantees without measuring kernel drops and end-to-end queue loss under a reproducible workload.

## Current limitations

- Linux AF_PACKET/TPACKET_V3 capture and PACKET_STATISTICS packet/drop/freeze counters are implemented. Ring-overflow fault injection, promiscuous-mode control and performance acceptance are pending.
- Windows has an opt-in NDISAPI adapter source, but it has not yet been compiled or validated against a specific SDK/driver/Windows 11 build. The WinpkFilter driver is a separately installed component and must not be silently installed or redistributed without license review. macOS capture remains unsupported.
- C++ parses bounded L2-L4 metadata but does not yet reassemble IP fragments or TCP streams.
- Rust parses bounded HTTP/1 request headers, a DNS first question and SNI from a complete single-record TLS ClientHello. It does not reassemble TCP/TLS streams, parse full HTTP bodies or decrypt TLS.
- Rust parsing is not yet wired into the C++ packet engine through FFI.
- TLS decryption, PCAPNG/JSONL export and production SIEM integrations are not implemented.
