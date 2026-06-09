/*
 * Amni-Core OS -- SHAKE-256 / Keccak Sponge (FIPS 202)
 *
 * Quantum-safe extendable-output function (XOF).
 * Keccak-f[1600] with rate=1088, capacity=512 => 128-bit post-quantum security.
 */

#ifndef AMNI_CORE_KECCAK_H
#define AMNI_CORE_KECCAK_H

#include <stdint.h>

#define AMNI_KECCAK_STATE_SIZE     200u  /* 1600 bits = 200 bytes */
#define AMNI_KECCAK_RATE_SHAKE256  136u  /* r = 1088 bits = 136 bytes */
#define AMNI_KECCAK_ROUNDS          24u

typedef struct {
    uint64_t state[25];    /* 5x5 lane array, 1600 bits total */
    uint8_t  buf[AMNI_KECCAK_RATE_SHAKE256];
    uint32_t buf_pos;
    uint8_t  finalized;
} amni_keccak_ctx_t;

/* Initialise a Keccak sponge context (zero state). */
void amni_keccak_init(amni_keccak_ctx_t* ctx);

/* Absorb arbitrary data into the sponge. May be called multiple times. */
void amni_keccak_absorb(amni_keccak_ctx_t* ctx, const uint8_t* data, uint32_t len);

/* Finalize: apply SHAKE-256 domain separation + padding, run final permutation. */
void amni_keccak_finalize(amni_keccak_ctx_t* ctx);

/* Squeeze output bytes from the sponge. May be called multiple times (XOF). */
void amni_keccak_squeeze(amni_keccak_ctx_t* ctx, uint8_t* out, uint32_t len);

/* One-shot SHAKE-256: absorb data, squeeze out_len bytes. */
void amni_shake256(const uint8_t* data, uint32_t data_len,
                   uint8_t* out, uint32_t out_len);

#endif /* AMNI_CORE_KECCAK_H */
