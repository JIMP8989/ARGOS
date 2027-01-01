#ifndef ARGOS_RUST_FFI_H
#define ARGOS_RUST_FFI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ARGOS_RUST_STATUS_OK 0
#define ARGOS_RUST_STATUS_INCOMPLETE 1
#define ARGOS_RUST_STATUS_MALFORMED 2
#define ARGOS_RUST_STATUS_TOO_LARGE 3
#define ARGOS_RUST_STATUS_AMBIGUOUS 4
#define ARGOS_RUST_STATUS_NO_MATCH 5

typedef struct argos_rust_parse_result {
  uint32_t struct_size;
  int32_t status;
  uint32_t protocol;
  uint32_t flags;
  uint32_t field0_offset;
  uint32_t field0_length;
  uint32_t field1_offset;
  uint32_t field1_length;
  uint8_t value[256];
  uint32_t value_length;
  uint32_t aux0;
  uint32_t aux1;
} argos_rust_parse_result;

int32_t argos_rust_parse_http1(
    const uint8_t* input, uint32_t input_length,
    uint32_t max_header_bytes, uint32_t max_headers,
    argos_rust_parse_result* output);
int32_t argos_rust_parse_dns(
    const uint8_t* input, uint32_t input_length,
    argos_rust_parse_result* output);
int32_t argos_rust_parse_tls_client_hello(
    const uint8_t* input, uint32_t input_length,
    argos_rust_parse_result* output);

#ifdef __cplusplus
}
#endif

#endif
