#![no_main]

use argos_protocol::parse_http1_request_bytes;
use libfuzzer_sys::fuzz_target;

fuzz_target!(|data: &[u8]| {
    let _ = parse_http1_request_bytes(data, 8192, 128);
});
