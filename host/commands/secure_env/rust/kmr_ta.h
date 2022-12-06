#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Type for a function pointer to perform device operations.
typedef uint32_t (*KmrHmacFn)(void* trm, const uint8_t* data, uint32_t data_len,
                              uint8_t* tag, uint32_t tag_len);

// Main function for Rust implementation of KeyMint.
// - fd_in: file descriptor for incoming serialized request messages
// - fd_out: file descriptor for outgoing serialized response messages
// - security_level: security level to advertize; should be one of the integer
//   values from SecurityLevel.aidl.
// - hmac_fn: function pointer for provided TPM-backed HMAC function.
// - trm: pointer to a valid `TpmResourceManager`, which must remain valid
//   for the entire duration of the function execution.
void kmr_ta_main(int fd_in, int fd_out, int security_level, KmrHmacFn hmac_fn,
                 void* trm);

#ifdef __cplusplus
}
#endif
