#![no_main]

use argos_protocol::parse_tls_client_hello_sni;
use libfuzzer_sys::fuzz_target;

fuzz_target!(|data: &[u8]| {
    let _ = parse_tls_client_hello_sni(data);
});
