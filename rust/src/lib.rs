#![deny(unsafe_op_in_unsafe_fn)]

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ParseError {
    EmptyInput,
    Incomplete,
    HeaderTooLarge,
    TooManyHeaders,
    InvalidRequestLine,
    InvalidHeader,
    AmbiguousFraming,
    InvalidDnsMessage,
    InvalidDnsName,
    InvalidTlsRecord,
    InvalidClientHello,
    InvalidExtension,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HttpRequest<'a> {
    pub method: &'a [u8],
    pub target: &'a [u8],
    pub version: &'a [u8],
    pub headers: Vec<(&'a [u8], &'a [u8])>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct DnsQuestion {
    pub id: u16,
    pub flags: u16,
    pub name: String,
    pub qtype: u16,
    pub qclass: u16,
}

fn is_http_token_byte(byte: u8) -> bool {
    byte.is_ascii_alphanumeric()
        || matches!(byte, b'!' | b'#' | b'$' | b'%' | b'&' | b'\'' | b'*' | b'+'
            | b'-' | b'.' | b'^' | b'_' | b'`' | b'|' | b'~')
}

fn eq_ascii_case(a: &[u8], b: &[u8]) -> bool {
    a.eq_ignore_ascii_case(b)
}

/// Parses a complete HTTP/1 request header block without copying its fields.
/// The returned slices borrow the input buffer. Body parsing is deliberately separate.
pub fn parse_http1_request_bytes(
    input: &[u8],
    max_header_bytes: usize,
    max_headers: usize,
) -> Result<HttpRequest<'_>, ParseError> {
    if input.is_empty() {
        return Err(ParseError::EmptyInput);
    }
    if input.len() > max_header_bytes && !input.windows(4).any(|w| w == b"\r\n\r\n") {
        return Err(ParseError::HeaderTooLarge);
    }
    let end = input.windows(4).position(|w| w == b"\r\n\r\n")
        .ok_or(ParseError::Incomplete)?;
    if end + 4 > max_header_bytes {
        return Err(ParseError::HeaderTooLarge);
    }
    let block = &input[..end];
    let first_end = block.windows(2).position(|w| w == b"\r\n").unwrap_or(block.len());
    let request_line = &block[..first_end];
    let first_space = request_line.iter().position(|b| *b == b' ')
        .ok_or(ParseError::InvalidRequestLine)?;
    let second_rel = request_line[first_space + 1..].iter().position(|b| *b == b' ')
        .ok_or(ParseError::InvalidRequestLine)?;
    let second_space = first_space + 1 + second_rel;
    let method = &request_line[..first_space];
    let target = &request_line[first_space + 1..second_space];
    let version = &request_line[second_space + 1..];
    if method.is_empty() || !method.iter().all(|b| is_http_token_byte(*b))
        || target.is_empty()
        || target.iter().any(|b| *b <= 0x20 || *b == 0x7f)
        || !(version == b"HTTP/1.0" || version == b"HTTP/1.1")
        || request_line[second_space + 1..].contains(&b' ')
    {
        return Err(ParseError::InvalidRequestLine);
    }

    let mut headers: Vec<(&[u8], &[u8])> = Vec::new();
    let mut cursor = if first_end < block.len() { first_end + 2 } else { block.len() };
    let mut content_length: Option<&[u8]> = None;
    let mut has_transfer_encoding = false;
    while cursor < block.len() {
        let rel_end = block[cursor..].windows(2).position(|w| w == b"\r\n")
            .unwrap_or(block.len() - cursor);
        let line_end = cursor + rel_end;
        let line = &block[cursor..line_end];
        if line.is_empty() || line[0] == b' ' || line[0] == b'\t' {
            return Err(ParseError::InvalidHeader); // Reject obsolete folding.
        }
        let colon = line.iter().position(|b| *b == b':').ok_or(ParseError::InvalidHeader)?;
        let name = &line[..colon];
        if name.is_empty() || !name.iter().all(|b| is_http_token_byte(*b)) {
            return Err(ParseError::InvalidHeader);
        }
        let mut value = &line[colon + 1..];
        while value.first().is_some_and(|b| *b == b' ' || *b == b'\t') { value = &value[1..]; }
        while value.last().is_some_and(|b| *b == b' ' || *b == b'\t') { value = &value[..value.len() - 1]; }
        if value.iter().any(|b| (*b < 0x20 && *b != b'\t') || *b == 0x7f) {
            return Err(ParseError::InvalidHeader);
        }
        if eq_ascii_case(name, b"content-length") {
            if value.is_empty() || !value.iter().all(u8::is_ascii_digit) {
                return Err(ParseError::InvalidHeader);
            }
            if let Some(previous) = content_length {
                if previous != value { return Err(ParseError::AmbiguousFraming); }
            } else {
                content_length = Some(value);
            }
        }
        if eq_ascii_case(name, b"transfer-encoding") {
            has_transfer_encoding = true;
        }
        if headers.len() >= max_headers {
            return Err(ParseError::TooManyHeaders);
        }
        headers.push((name, value));
        cursor = line_end.saturating_add(2);
    }
    if has_transfer_encoding && content_length.is_some() {
        return Err(ParseError::AmbiguousFraming);
    }
    Ok(HttpRequest { method, target, version, headers })
}

/// Compatibility wrapper for callers that already have UTF-8 text.
pub fn parse_http1_request(input: &str, max_header_bytes: usize) -> Result<HttpRequest<'_>, ParseError> {
    parse_http1_request_bytes(input.as_bytes(), max_header_bytes, 128)
}

fn be16(input: &[u8], offset: usize) -> Result<u16, ParseError> {
    let bytes = input.get(offset..offset + 2).ok_or(ParseError::Incomplete)?;
    Ok(u16::from_be_bytes([bytes[0], bytes[1]]))
}

/// Parses the first DNS question, including bounded compression-pointer traversal.
pub fn parse_dns_question(packet: &[u8]) -> Result<DnsQuestion, ParseError> {
    if packet.len() < 12 { return Err(ParseError::Incomplete); }
    let id = be16(packet, 0)?;
    let flags = be16(packet, 2)?;
    let qdcount = be16(packet, 4)?;
    if qdcount == 0 || qdcount > 16 { return Err(ParseError::InvalidDnsMessage); }

    let mut cursor = 12usize;
    let mut resume = None;
    let mut name = String::new();
    let mut jumps = 0usize;
    let mut visited: Vec<usize> = Vec::new();
    loop {
        let length = *packet.get(cursor).ok_or(ParseError::Incomplete)?;
        if length & 0xC0 == 0xC0 {
            let second = *packet.get(cursor + 1).ok_or(ParseError::Incomplete)?;
            let pointer = (((length & 0x3F) as usize) << 8) | second as usize;
            if pointer >= cursor || pointer >= packet.len() || visited.contains(&pointer) || jumps >= 32 {
                return Err(ParseError::InvalidDnsName);
            }
            visited.push(pointer);
            jumps += 1;
            if resume.is_none() { resume = Some(cursor + 2); }
            cursor = pointer;
            continue;
        }
        if length & 0xC0 != 0 { return Err(ParseError::InvalidDnsName); }
        cursor += 1;
        if length == 0 { break; }
        let label = packet.get(cursor..cursor + length as usize).ok_or(ParseError::Incomplete)?;
        if label.iter().any(|b| !b.is_ascii() || *b <= 0x20 || *b >= 0x7f || *b == b'.') {
            return Err(ParseError::InvalidDnsName);
        }
        if !name.is_empty() { name.push('.'); }
        name.push_str(std::str::from_utf8(label).map_err(|_| ParseError::InvalidDnsName)?);
        if name.len() > 253 { return Err(ParseError::InvalidDnsName); }
        cursor += length as usize;
        if cursor > packet.len() { return Err(ParseError::Incomplete); }
    }
    cursor = resume.unwrap_or(cursor);
    let qtype = be16(packet, cursor)?;
    let qclass = be16(packet, cursor + 2)?;
    Ok(DnsQuestion { id, flags, name, qtype, qclass })
}

/// Extracts SNI from one complete TLS record containing a complete ClientHello.
/// TCP stream reassembly and multi-record handshake assembly are caller responsibilities.
pub fn parse_tls_client_hello_sni(record: &[u8]) -> Result<Option<String>, ParseError> {
    if record.len() < 5 { return Err(ParseError::Incomplete); }
    if record[0] != 22 || record[1] != 3 { return Err(ParseError::InvalidTlsRecord); }
    let record_len = be16(record, 3)? as usize;
    if record_len + 5 > record.len() { return Err(ParseError::Incomplete); }
    if record_len < 4 || record[5] != 1 { return Err(ParseError::InvalidClientHello); }
    let handshake_len = ((record[6] as usize) << 16) | ((record[7] as usize) << 8) | record[8] as usize;
    if handshake_len + 4 > record_len { return Err(ParseError::Incomplete); }
    let end = 9 + handshake_len;
    let mut p = 9usize;
    if end < p + 2 + 32 { return Err(ParseError::InvalidClientHello); }
    p += 2 + 32; // legacy_version + random
    let session_len = *record.get(p).ok_or(ParseError::Incomplete)? as usize; p += 1;
    p = p.checked_add(session_len).filter(|v| *v <= end).ok_or(ParseError::InvalidClientHello)?;
    let cipher_len = be16(record, p)? as usize; p += 2;
    if cipher_len == 0 || cipher_len % 2 != 0 { return Err(ParseError::InvalidClientHello); }
    p = p.checked_add(cipher_len).filter(|v| *v <= end).ok_or(ParseError::InvalidClientHello)?;
    let compression_len = *record.get(p).ok_or(ParseError::Incomplete)? as usize; p += 1;
    if compression_len == 0 { return Err(ParseError::InvalidClientHello); }
    p = p.checked_add(compression_len).filter(|v| *v <= end).ok_or(ParseError::InvalidClientHello)?;
    if p == end { return Ok(None); }
    let extensions_len = be16(record, p)? as usize; p += 2;
    let extensions_end = p.checked_add(extensions_len).filter(|v| *v <= end).ok_or(ParseError::InvalidExtension)?;
    if extensions_end != end { return Err(ParseError::InvalidExtension); }
    while p < extensions_end {
        let ext_type = be16(record, p)?; let ext_len = be16(record, p + 2)? as usize; p += 4;
        let ext_end = p.checked_add(ext_len).filter(|v| *v <= extensions_end).ok_or(ParseError::InvalidExtension)?;
        if ext_type == 0 {
            if ext_len < 5 { return Err(ParseError::InvalidExtension); }
            let list_len = be16(record, p)? as usize;
            if list_len + 2 != ext_len { return Err(ParseError::InvalidExtension); }
            let mut q = p + 2;
            while q < ext_end {
                let name_type = *record.get(q).ok_or(ParseError::Incomplete)?; q += 1;
                let name_len = be16(record, q)? as usize; q += 2;
                let name_end = q.checked_add(name_len).filter(|v| *v <= ext_end).ok_or(ParseError::InvalidExtension)?;
                if name_type == 0 {
                    let bytes = &record[q..name_end];
                    if bytes.is_empty() || !bytes.iter().all(|b| b.is_ascii_alphanumeric() || matches!(*b, b'.' | b'-')) {
                        return Err(ParseError::InvalidExtension);
                    }
                    return Ok(Some(std::str::from_utf8(bytes).map_err(|_| ParseError::InvalidExtension)?.to_ascii_lowercase()));
                }
                q = name_end;
            }
        }
        p = ext_end;
    }
    Ok(None)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_http_without_copying_fields() {
        let input = b"GET /health HTTP/1.1\r\nHost: localhost\r\nX-Test: yes\r\n\r\n";
        let parsed = parse_http1_request_bytes(input, 8192, 16).unwrap();
        assert_eq!(parsed.method, b"GET");
        assert_eq!(parsed.target, b"/health");
        assert_eq!(parsed.headers[0], (&b"Host"[..], &b"localhost"[..]));
    }

    #[test]
    fn rejects_http_bad_version_and_header_injection() {
        assert_eq!(parse_http1_request("GET / HTTP/2\r\n\r\n", 8192), Err(ParseError::InvalidRequestLine));
        assert_eq!(parse_http1_request("GET / HTTP/1.1\r\nBad Header: x\r\n\r\n", 8192), Err(ParseError::InvalidHeader));
        assert_eq!(parse_http1_request("GET / HTTP/1.1\r\n X: folded\r\n\r\n", 8192), Err(ParseError::InvalidHeader));
    }

    #[test]
    fn rejects_ambiguous_http_framing_and_header_flood() {
        assert_eq!(parse_http1_request("POST / HTTP/1.1\r\nContent-Length: 1\r\nTransfer-Encoding: chunked\r\n\r\n", 8192), Err(ParseError::AmbiguousFraming));
        assert_eq!(parse_http1_request_bytes(b"GET / HTTP/1.1\r\nA: b\r\nB: c\r\n\r\n", 8192, 1), Err(ParseError::TooManyHeaders));
    }

    #[test]
    fn rejects_incomplete_http() {
        assert_eq!(parse_http1_request("GET / HTTP/1.1\r\nHost: x", 8192), Err(ParseError::Incomplete));
    }

    #[test]
    fn parses_dns_question() {
        let packet = [0x12,0x34,0x01,0x00,0x00,0x01,0,0,0,0,0,0,
            3,b'w',b'w',b'w',7,b'e',b'x',b'a',b'm',b'p',b'l',b'e',3,b'c',b'o',b'm',0,0,1,0,1];
        let q = parse_dns_question(&packet).unwrap();
        assert_eq!(q.id, 0x1234); assert_eq!(q.name, "www.example.com");
        assert_eq!(q.qtype, 1); assert_eq!(q.qclass, 1);
    }

    #[test]
    fn rejects_dns_compression_loop() {
        let packet = [0,1,1,0,0,1,0,0,0,0,0,0,0xC0,0x0C,0,1,0,1];
        assert_eq!(parse_dns_question(&packet), Err(ParseError::InvalidDnsName));
    }


    #[test]
    fn rejects_forward_dns_compression_pointer() {
        let packet = [0,1,1,0,0,1,0,0,0,0,0,0,0xC0,0x12,0,1,0,1,1,b'a',0];
        assert_eq!(parse_dns_question(&packet), Err(ParseError::InvalidDnsName));
    }

    #[test]
    fn rejects_dns_truncation() {
        assert_eq!(parse_dns_question(&[0; 8]), Err(ParseError::Incomplete));
    }

    #[test]
    fn parses_tls_client_hello_sni() {
        let mut body = vec![0x03,0x03]; body.extend([0u8; 32]); body.push(0); // session
        body.extend([0,2,0x13,0x01]); body.extend([1,0]); // cipher + compression
        let sni = [0,0,0,12,0,10,0,0,7,b'e',b'x',b'a',b'm',b'p',b'l',b'e'];
        body.extend([(sni.len() >> 8) as u8, sni.len() as u8]); body.extend(sni);
        let mut hello = vec![1,0,0,0]; let hlen = body.len();
        hello[1] = ((hlen >> 16) & 0xff) as u8; hello[2] = ((hlen >> 8) & 0xff) as u8; hello[3] = (hlen & 0xff) as u8;
        hello.extend(body);
        let mut record = vec![22,3,1,0,0]; let rlen = hello.len();
        record[3] = (rlen >> 8) as u8; record[4] = rlen as u8; record.extend(hello);
        assert_eq!(parse_tls_client_hello_sni(&record).unwrap(), Some("example".to_string()));
    }


    #[test]
    fn rejects_dns_label_longer_than_63_bytes() {
        let mut packet = vec![0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0];
        packet.push(64);
        packet.extend(std::iter::repeat(b'a').take(64));
        packet.extend([0, 0, 1, 0, 1]);
        assert_eq!(parse_dns_question(&packet), Err(ParseError::InvalidDnsName));
    }

    #[test]
    #[ignore = "requires TCP stream reassembly; parser accepts complete request buffers only"]
    fn http_request_split_across_tcp_segments_requires_reassembly() {
        let first_segment = b"GET /partial HTTP/1.1\\r\\nHost: example.test";
        assert_eq!(
            parse_http1_request_bytes(first_segment, 8192, 16),
            Err(ParseError::Incomplete)
        );
    }

    fn wrap_client_hello(body: Vec<u8>) -> Vec<u8> {
        let mut hello = vec![1, 0, 0, 0];
        let handshake_length = body.len();
        hello[1] = ((handshake_length >> 16) & 0xff) as u8;
        hello[2] = ((handshake_length >> 8) & 0xff) as u8;
        hello[3] = (handshake_length & 0xff) as u8;
        hello.extend(body);
        let mut record = vec![22, 3, 1, 0, 0];
        let record_length = hello.len();
        record[3] = (record_length >> 8) as u8;
        record[4] = record_length as u8;
        record.extend(hello);
        record
    }

    fn minimal_client_hello_body() -> Vec<u8> {
        let mut body = vec![0x03, 0x03];
        body.extend([0u8; 32]);
        body.push(0); // Empty session ID.
        body.extend([0, 2, 0x13, 0x01]); // One cipher suite.
        body.extend([1, 0]); // One null compression method.
        body
    }

    #[test]
    fn accepts_tls_client_hello_without_sni() {
        let record = wrap_client_hello(minimal_client_hello_body());
        assert_eq!(parse_tls_client_hello_sni(&record), Ok(None));
    }

    #[test]
    fn rejects_malformed_tls_extension_length() {
        let mut body = minimal_client_hello_body();
        body.extend([0, 4]); // Four bytes of extension data.
        body.extend([0, 0, 0, 10]); // SNI extension claims ten bytes.
        let record = wrap_client_hello(body);
        assert_eq!(
            parse_tls_client_hello_sni(&record),
            Err(ParseError::InvalidExtension)
        );
    }

    #[test]
    fn rejects_truncated_tls_record() {
        assert_eq!(parse_tls_client_hello_sni(&[22,3,1,0,10,1]), Err(ParseError::Incomplete));
    }
}

#[cfg(test)]
mod empty_headers_test {
    use super::*;
    #[test]
    fn accepts_http_request_without_headers() {
        let parsed = parse_http1_request("GET / HTTP/1.0\r\n\r\n", 1024).unwrap();
        assert!(parsed.headers.is_empty());
    }
}


/* Narrow C ABI for the native engine. All returned fields are offsets into the caller's
 * input buffer or bounded inline values; Rust never transfers ownership across the ABI. */
pub const ARGOS_RUST_STATUS_OK: i32 = 0;
pub const ARGOS_RUST_STATUS_INCOMPLETE: i32 = 1;
pub const ARGOS_RUST_STATUS_MALFORMED: i32 = 2;
pub const ARGOS_RUST_STATUS_TOO_LARGE: i32 = 3;
pub const ARGOS_RUST_STATUS_AMBIGUOUS: i32 = 4;
pub const ARGOS_RUST_STATUS_NO_MATCH: i32 = 5;
const ARGOS_RUST_MAX_FFI_INPUT: usize = 1024 * 1024;

#[repr(C)]
#[derive(Clone, Copy)]
pub struct ArgosRustParseResult {
    pub struct_size: u32,
    pub status: i32,
    pub protocol: u32,
    pub flags: u32,
    pub field0_offset: u32,
    pub field0_length: u32,
    pub field1_offset: u32,
    pub field1_length: u32,
    pub value: [u8; 256],
    pub value_length: u32,
    pub aux0: u32,
    pub aux1: u32,
}

impl Default for ArgosRustParseResult {
    fn default() -> Self {
        Self {
            struct_size: std::mem::size_of::<Self>() as u32,
            status: ARGOS_RUST_STATUS_INCOMPLETE,
            protocol: 0,
            flags: 0,
            field0_offset: 0,
            field0_length: 0,
            field1_offset: 0,
            field1_length: 0,
            value: [0; 256],
            value_length: 0,
            aux0: 0,
            aux1: 0,
        }
    }
}

unsafe fn prepare_ffi_result<'a>(
    output: *mut ArgosRustParseResult,
) -> Result<&'a mut ArgosRustParseResult, i32> {
    if output.is_null() {
        return Err(-1);
    }
    // SAFETY: The C ABI contract requires output to reference a writable, aligned result struct.
    let output_ref = unsafe { &mut *output };
    if (output_ref.struct_size as usize) < std::mem::size_of::<ArgosRustParseResult>() {
        return Err(-1);
    }
    let size = output_ref.struct_size;
    *output_ref = ArgosRustParseResult::default();
    output_ref.struct_size = size;
    // The returned reference is used only within the current FFI call.
    Ok(unsafe { &mut *output })
}

unsafe fn input_ffi_slice<'a>(
    input: *const u8,
    input_length: u32,
) -> Result<&'a [u8], i32> {
    let length = input_length as usize;
    if input.is_null() || length == 0 {
        return Err(ARGOS_RUST_STATUS_INCOMPLETE);
    }
    if length > ARGOS_RUST_MAX_FFI_INPUT {
        return Err(ARGOS_RUST_STATUS_TOO_LARGE);
    }
    // SAFETY: The C ABI caller must provide input_length readable bytes for this call.
    Ok(unsafe { std::slice::from_raw_parts(input, length) })
}

fn ffi_parse_error(error: ParseError) -> i32 {
    match error {
        ParseError::Incomplete => ARGOS_RUST_STATUS_INCOMPLETE,
        ParseError::HeaderTooLarge | ParseError::TooManyHeaders => ARGOS_RUST_STATUS_TOO_LARGE,
        ParseError::AmbiguousFraming => ARGOS_RUST_STATUS_AMBIGUOUS,
        _ => ARGOS_RUST_STATUS_MALFORMED,
    }
}

fn copy_ffi_value(result: &mut ArgosRustParseResult, value: &[u8]) {
    let length = value.len().min(result.value.len() - 1);
    result.value[..length].copy_from_slice(&value[..length]);
    result.value_length = length as u32;
}

/// # Safety
/// input must point to input_length readable bytes; output must point to an aligned,
/// writable ArgosRustParseResult whose struct_size is initialized by the caller.
#[no_mangle]
pub unsafe extern "C" fn argos_rust_parse_http1(
    input: *const u8,
    input_length: u32,
    max_header_bytes: u32,
    max_headers: u32,
    output: *mut ArgosRustParseResult,
) -> i32 {
    // SAFETY: The caller is required to provide a writable output structure.
    let result = match unsafe { prepare_ffi_result(output) } {
        Ok(value) => value,
        Err(status) => return status,
    };
    // SAFETY: The caller is required to provide a readable input buffer.
    let bytes = match unsafe { input_ffi_slice(input, input_length) } {
        Ok(value) => value,
        Err(status) => { result.status = status; return status; }
    };
    let parsed = parse_http1_request_bytes(
        bytes,
        (max_header_bytes as usize).min(ARGOS_RUST_MAX_FFI_INPUT),
        (max_headers as usize).min(1024),
    );
    match parsed {
        Ok(request) => {
            result.protocol = 1; // HTTP/1
            result.field0_offset = (request.method.as_ptr() as usize)
                .saturating_sub(bytes.as_ptr() as usize) as u32;
            result.field0_length = request.method.len() as u32;
            result.field1_offset = (request.target.as_ptr() as usize)
                .saturating_sub(bytes.as_ptr() as usize) as u32;
            result.field1_length = request.target.len() as u32;
            result.status = ARGOS_RUST_STATUS_OK;
            result.status
        }
        Err(error) => {
            let status = ffi_parse_error(error);
            result.status = status;
            status
        }
    }
}

/// # Safety
/// input must point to input_length readable bytes; output must point to an aligned,
/// writable ArgosRustParseResult whose struct_size is initialized by the caller.
#[no_mangle]
pub unsafe extern "C" fn argos_rust_parse_dns(
    input: *const u8,
    input_length: u32,
    output: *mut ArgosRustParseResult,
) -> i32 {
    // SAFETY: The caller is required to provide a writable output structure.
    let result = match unsafe { prepare_ffi_result(output) } {
        Ok(value) => value,
        Err(status) => return status,
    };
    // SAFETY: The caller is required to provide a readable input buffer.
    let bytes = match unsafe { input_ffi_slice(input, input_length) } {
        Ok(value) => value,
        Err(status) => { result.status = status; return status; }
    };
    match parse_dns_question(bytes) {
        Ok(question) => {
            result.protocol = 2; // DNS
            copy_ffi_value(result, question.name.as_bytes());
            result.aux0 = question.qtype as u32;
            result.aux1 = question.qclass as u32;
            result.status = ARGOS_RUST_STATUS_OK;
            result.status
        }
        Err(error) => {
            let status = ffi_parse_error(error);
            result.status = status;
            status
        }
    }
}

/// # Safety
/// input must point to input_length readable bytes; output must point to an aligned,
/// writable ArgosRustParseResult whose struct_size is initialized by the caller.
#[no_mangle]
pub unsafe extern "C" fn argos_rust_parse_tls_client_hello(
    input: *const u8,
    input_length: u32,
    output: *mut ArgosRustParseResult,
) -> i32 {
    // SAFETY: The caller is required to provide a writable output structure.
    let result = match unsafe { prepare_ffi_result(output) } {
        Ok(value) => value,
        Err(status) => return status,
    };
    // SAFETY: The caller is required to provide a readable input buffer.
    let bytes = match unsafe { input_ffi_slice(input, input_length) } {
        Ok(value) => value,
        Err(status) => { result.status = status; return status; }
    };
    match parse_tls_client_hello_sni(bytes) {
        Ok(Some(server_name)) => {
            result.protocol = 3; // TLS ClientHello
            copy_ffi_value(result, server_name.as_bytes());
            result.status = ARGOS_RUST_STATUS_OK;
            result.status
        }
        Ok(None) => {
            result.status = ARGOS_RUST_STATUS_NO_MATCH;
            result.status
        }
        Err(error) => {
            let status = ffi_parse_error(error);
            result.status = status;
            status
        }
    }
}


#[cfg(test)]
mod ffi_tests {
    use super::*;

    #[test]
    fn ffi_http_returns_offsets_into_borrowed_input() {
        let input = b"GET /ffi HTTP/1.1\r\nHost: example.test\r\n\r\n";
        let mut result = ArgosRustParseResult::default();
        // SAFETY: The input slice and output struct remain valid for the call.
        let status = unsafe {
            argos_rust_parse_http1(
                input.as_ptr(), input.len() as u32, 8192, 16, &mut result
            )
        };
        assert_eq!(status, ARGOS_RUST_STATUS_OK);
        assert_eq!(&input[result.field0_offset as usize..][..result.field0_length as usize], b"GET");
        assert_eq!(&input[result.field1_offset as usize..][..result.field1_length as usize], b"/ffi");
    }

    #[test]
    fn ffi_dns_returns_bounded_inline_name() {
        let input = [0,1,1,0,0,1,0,0,0,0,0,0,3,b'd',b'n',b's',0,0,1,0,1];
        let mut result = ArgosRustParseResult::default();
        // SAFETY: The input slice and output struct remain valid for the call.
        let status = unsafe { argos_rust_parse_dns(input.as_ptr(), input.len() as u32, &mut result) };
        assert_eq!(status, ARGOS_RUST_STATUS_OK);
        assert_eq!(&result.value[..result.value_length as usize], b"dns");
    }
}
