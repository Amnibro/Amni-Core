/*
 * Amni-Core OS -- Quantum Crypto Orchestration
 *
 * Combines PBKDF2 key derivation + Reffelt-256 encryption + SHAKE-256 MAC.
 */

#include "amni_core/qcrypto.h"
#include "amni_core/crypto.h"
#include <string.h>

/* ================================================================
 * PBKDF2-HMAC-SHA256 (RFC 2898)
 * Uses amni_hmac_sha256 from crypto.c
 * ================================================================ */

static void pbkdf2_hmac_sha256(const uint8_t* password, uint32_t pw_len,
                                const uint8_t* salt, uint32_t salt_len,
                                uint32_t iterations,
                                uint8_t* out, uint32_t dk_len) {
    uint32_t blocks_needed = (dk_len + AMNI_SHA256_DIGEST_SIZE - 1) / AMNI_SHA256_DIGEST_SIZE;
    uint32_t block_idx, iter, j;
    uint8_t U[AMNI_SHA256_DIGEST_SIZE];
    uint8_t T[AMNI_SHA256_DIGEST_SIZE];
    /* salt || INT(i) buffer */
    uint8_t salt_block[AMNI_QCRYPTO_SALT_SIZE + 4];
    uint32_t out_pos = 0;

    for (block_idx = 1; block_idx <= blocks_needed; block_idx++) {
        /* First iteration: U_1 = HMAC(password, salt || INT(i)) */
        uint32_t sb_len = salt_len;
        if (sb_len > AMNI_QCRYPTO_SALT_SIZE) sb_len = AMNI_QCRYPTO_SALT_SIZE;
        memcpy(salt_block, salt, sb_len);
        salt_block[sb_len + 0] = (uint8_t)(block_idx >> 24);
        salt_block[sb_len + 1] = (uint8_t)(block_idx >> 16);
        salt_block[sb_len + 2] = (uint8_t)(block_idx >> 8);
        salt_block[sb_len + 3] = (uint8_t)(block_idx);

        amni_hmac_sha256(password, pw_len, salt_block, sb_len + 4, U);
        memcpy(T, U, AMNI_SHA256_DIGEST_SIZE);

        /* Subsequent iterations: U_j = HMAC(password, U_{j-1}) */
        for (iter = 1; iter < iterations; iter++) {
            amni_hmac_sha256(password, pw_len, U, AMNI_SHA256_DIGEST_SIZE, U);
            for (j = 0; j < AMNI_SHA256_DIGEST_SIZE; j++)
                T[j] ^= U[j];
        }

        /* Copy to output */
        {
            uint32_t copy_len = dk_len - out_pos;
            if (copy_len > AMNI_SHA256_DIGEST_SIZE) copy_len = AMNI_SHA256_DIGEST_SIZE;
            memcpy(out + out_pos, T, copy_len);
            out_pos += copy_len;
        }
    }
}

/* ================================================================
 * Constant-time comparison (prevents timing side-channel)
 * ================================================================ */

static int ct_compare(const uint8_t* a, const uint8_t* b, uint32_t len) {
    uint8_t diff = 0;
    uint32_t i;
    for (i = 0; i < len; i++)
        diff |= a[i] ^ b[i];
    return diff == 0;
}

/* ================================================================
 * Public API
 * ================================================================ */

void amni_qcrypto_init(amni_qcrypto_ctx_t* ctx,
                       const uint8_t* password, uint32_t pw_len,
                       const uint8_t salt[AMNI_QCRYPTO_SALT_SIZE],
                       uint32_t iterations) {
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
    memcpy(ctx->salt, salt, AMNI_QCRYPTO_SALT_SIZE);

    /* Derive 64-byte key via PBKDF2 */
    pbkdf2_hmac_sha256(password, pw_len,
                       salt, AMNI_QCRYPTO_SALT_SIZE,
                       iterations,
                       ctx->derived_key, AMNI_REFFELT_KEY_SIZE);

    /* Init Reffelt cipher with derived key */
    amni_reffelt_init(&ctx->cipher, ctx->derived_key);
    ctx->initialized = 1;
}

void amni_qcrypto_seal(amni_qcrypto_ctx_t* ctx,
                       const uint8_t* plaintext, uint32_t len,
                       uint8_t* ciphertext,
                       uint8_t tag[AMNI_QCRYPTO_TAG_SIZE]) {
    amni_keccak_ctx_t mac;

    if (!ctx || !ctx->initialized || !plaintext || !ciphertext || !tag) return;

    /* Re-init cipher for each seal operation to reset sponge state */
    amni_reffelt_init(&ctx->cipher, ctx->derived_key);

    /* Encrypt */
    amni_reffelt_encrypt(&ctx->cipher, plaintext, ciphertext, len);

    /* Compute SHAKE-256 tag over ciphertext */
    amni_keccak_init(&mac);
    amni_keccak_absorb(&mac, ctx->derived_key, AMNI_REFFELT_KEY_SIZE);
    amni_keccak_absorb(&mac, ciphertext, len);
    amni_keccak_finalize(&mac);
    amni_keccak_squeeze(&mac, tag, AMNI_QCRYPTO_TAG_SIZE);
}

int amni_qcrypto_open(amni_qcrypto_ctx_t* ctx,
                      const uint8_t* ciphertext, uint32_t len,
                      const uint8_t tag[AMNI_QCRYPTO_TAG_SIZE],
                      uint8_t* plaintext) {
    amni_keccak_ctx_t mac;
    uint8_t computed_tag[AMNI_QCRYPTO_TAG_SIZE];

    if (!ctx || !ctx->initialized || !ciphertext || !tag || !plaintext) return 0;

    /* Verify SHAKE-256 tag first */
    amni_keccak_init(&mac);
    amni_keccak_absorb(&mac, ctx->derived_key, AMNI_REFFELT_KEY_SIZE);
    amni_keccak_absorb(&mac, ciphertext, len);
    amni_keccak_finalize(&mac);
    amni_keccak_squeeze(&mac, computed_tag, AMNI_QCRYPTO_TAG_SIZE);

    if (!ct_compare(computed_tag, tag, AMNI_QCRYPTO_TAG_SIZE))
        return 0;

    /* Re-init cipher for decrypt (must match encrypt sponge state) */
    amni_reffelt_init(&ctx->cipher, ctx->derived_key);

    /* Decrypt */
    amni_reffelt_decrypt(&ctx->cipher, ciphertext, plaintext, len);
    return 1;
}

void amni_qcrypto_hash(const uint8_t* data, uint32_t len,
                       uint8_t* out, uint32_t out_len) {
    amni_shake256(data, len, out, out_len);
}
