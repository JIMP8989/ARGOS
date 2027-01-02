#![no_main]

use argos_protocol::parse_dns_question;
use libfuzzer_sys::fuzz_target;

fuzz_target!(|data: &[u8]| {
    let _ = parse_dns_question(data);
});
