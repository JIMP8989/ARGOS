# Security policy

Report vulnerabilities privately through GitHub Security Advisories; do not publish exploitable details in public issues.

Engineering requirements:
- Treat captured packets and protocol fields as untrusted input.
- Bound lengths, allocations, queues and parser loops.
- Avoid unsafe Rust unless a reviewed FFI boundary requires it.
- Keep capture privileges isolated to the capture adapter.
- Do not log payloads or credentials by default.
- Add regression tests for security-relevant parser fixes.

Current limitations: this foundation does not capture traffic. Its HTTP parser handles a bounded HTTP/1.x request-header section only; it does not reassemble streams, parse bodies or decrypt TLS.
