#![forbid(unsafe_code)]
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ParseError { EmptyInput, HeaderTooLarge, InvalidRequestLine, InvalidHeader }
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HttpRequest<'a> { pub method: &'a str, pub target: &'a str, pub version: &'a str, pub headers: Vec<(&'a str, &'a str)> }
/// Parses an HTTP/1.x request header section, bounded by max_header_bytes.
pub fn parse_http1_request(input: &str, max_header_bytes: usize) -> Result<HttpRequest<'_>, ParseError> {
    if input.is_empty() { return Err(ParseError::EmptyInput); }
    let boundary = input.find("\r\n\r\n").unwrap_or(input.len());
    if boundary > max_header_bytes { return Err(ParseError::HeaderTooLarge); }
    let mut lines = input[..boundary].split("\r\n");
    let request_line = lines.next().ok_or(ParseError::InvalidRequestLine)?;
    let mut parts = request_line.split_ascii_whitespace();
    let method = parts.next().ok_or(ParseError::InvalidRequestLine)?;
    let target = parts.next().ok_or(ParseError::InvalidRequestLine)?;
    let version = parts.next().ok_or(ParseError::InvalidRequestLine)?;
    if parts.next().is_some() || !version.starts_with("HTTP/1.") { return Err(ParseError::InvalidRequestLine); }
    let mut headers = Vec::new();
    for line in lines {
        if line.is_empty() { break; }
        let (name, value) = line.split_once(':').ok_or(ParseError::InvalidHeader)?;
        if name.is_empty() || name.bytes().any(|b| b <= 0x20 || b >= 0x7f) { return Err(ParseError::InvalidHeader); }
        headers.push((name, value.trim()));
    }
    Ok(HttpRequest { method, target, version, headers })
}
#[cfg(test)]
mod tests {
 use super::*;
 #[test] fn parses_request() {
  let p=parse_http1_request("GET /health HTTP/1.1\r\nHost: localhost\r\nX-Test: yes\r\n\r\n",8192).unwrap();
  assert_eq!(p.method,"GET"); assert_eq!(p.target,"/health"); assert_eq!(p.headers[0],("Host","localhost"));
 }
 #[test] fn rejects_bad_version() { assert_eq!(parse_http1_request("GET / HTTP/2\r\n\r\n",8192),Err(ParseError::InvalidRequestLine)); }
 #[test] fn enforces_limit() { assert_eq!(parse_http1_request("GET / HTTP/1.1\r\nLong: value\r\n\r\n",8),Err(ParseError::HeaderTooLarge)); }
 #[test] fn rejects_bad_header() { assert_eq!(parse_http1_request("GET / HTTP/1.1\r\nBroken\r\n\r\n",8192),Err(ParseError::InvalidHeader)); }
}
