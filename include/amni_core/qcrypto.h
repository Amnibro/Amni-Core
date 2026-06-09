/*
 * Amni-Core OS -- Quantum Crypto Orchestration
 *
 * High-level encrypt-then-MAC API combining:
 *   - PBKDF2-HMAC-SHA256 key derivation (from crypto.h)
 *   - Reffelt-256 SPN encryption (from reffelt.h)
 *   - SHAKE-256 authentication tags (from keccak.h)
 */

#ifndef AMNI_CORE_QCRYPTO_H
#define AMNI_CORE_QCRYPTO_H

#include <stdint.h>
#include "amni_core/keccak.h"
#include "amni_core/reffelt.h"

#define AMNI_QCRYPTO_SALT_SIZE   16u
#define AMNI_QCRYPTO_TAG_SIZE    32u  /* SHAKE-256 authentication tag */
#define AMNI_QCRYPTO_PBKDF2_FAST   10000u   /* 10k iterations (fast) */
#define AMNI_QCRYPTO_PBKDF2_SECURE 600000u  /* 600k iterations (secure, matches amni-crypt) */

typedef struct {
    amni_reffelt_ctx_t cipher;
    uint8_t  derived_key[AMNI_REFFELT_KEY_SIZE];
    uint8_t  salt[AMNI_QCRYPTO_SALT_SIZE];
    uint8_t  initialized;
} amni_qcrypto_ctx_t;

/* Derive key from password via PBKDF2-HMAC-SHA256 and init Reffelt cipher. */
void amni_qcrypto_init(amni_qcrypto_ctx_t* ctx,
                       const uint8_t* password, uint32_t pw_len,
                       const uint8_t salt[AMNI_QCRYPTO_SALT_SIZE],
                       uint32_t iterations);

/* Encrypt-then-MAC: Reffelt-SPN encrypt, then SHAKE-256 tag.
 * ciphertext buffer must be at least len bytes (rounded up to 256-byte blocks).
 * tag receives a 32-byte authentication tag. */
void amni_qcrypto_seal(amni_qcrypto_ctx_t* ctx,
                       const uint8_t* plaintext, uint32_t len,
                       uint8_t* ciphertext,
                       uint8_t tag[AMNI_QCRYPTO_TAG_SIZE]);

/* Verify MAC then decrypt. Returns 1 on success, 0 if tag mismatch. */
int amni_qcrypto_open(amni_qcrypto_ctx_t* ctx,
                      const uint8_t* ciphertext, uint32_t len,
                      const uint8_t tag[AMNI_QCRYPTO_TAG_SIZE],
                      uint8_t* plaintext);

/* One-shot SHAKE-256 hash (convenience wrapper). */
void amni_qcrypto_hash(const uint8_t* data, uint32_t len,
                       uint8_t* out, uint32_t out_len);

#endif /* AMNI_CORE_QCRYPTO_H */
