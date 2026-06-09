/*
 * Amni-Core OS -- SHAKE-256 / Keccak-f[1600] (FIPS 202)
 *
 * Pure integer implementation, freestanding-compatible.
 * Reference: NIST FIPS 202 — SHA-3 Standard.
 */

#include "amni_core/keccak.h"
#include <string.h>

/* ================================================================
 * Keccak-f[1600] round constants (iota step)
 * ================================================================ */

static const uint64_t RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL,
    0x800000000000808AULL, 0x8000000080008000ULL,
    0x000000000000808BULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008AULL, 0x0000000000000088ULL,
    0x0000000080008009ULL, 0x000000008000000AULL,
    0x000000008000808BULL, 0x800000000000008BULL,
    0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800AULL, 0x800000008000000AULL,
    0x8000000080008081ULL, 0x8000000000008080ULL,
    0x0000000080000001ULL, 0x8000000080008008ULL
};

/* Rotation offsets for rho step (indexed as state[x + 5*y]) */
static const unsigned int ROT[25] = {
     0,  1, 62, 28, 27,
    36, 44,  6, 55, 20,
     3, 10, 43, 25, 39,
    41, 45, 15, 21,  8,
    18,  2, 61, 56, 14
};

/* ================================================================
 * Keccak-f[1600] permutation
 * ================================================================ */

static uint64_t rotl64(uint64_t x, unsigned int n) {
    return (x << n) | (x >> (64 - n));
}

static void keccak_f1600(uint64_t state[25]) {
    uint64_t C[5], D[5], B[25];
    int round;

    for (round = 0; round < 24; round++) {
        /* Theta */
        C[0] = state[0] ^ state[5] ^ state[10] ^ state[15] ^ state[20];
        C[1] = state[1] ^ state[6] ^ state[11] ^ state[16] ^ state[21];
        C[2] = state[2] ^ state[7] ^ state[12] ^ state[17] ^ state[22];
        C[3] = state[3] ^ state[8] ^ state[13] ^ state[18] ^ state[23];
        C[4] = state[4] ^ state[9] ^ state[14] ^ state[19] ^ state[24];

        D[0] = C[4] ^ rotl64(C[1], 1);
        D[1] = C[0] ^ rotl64(C[2], 1);
        D[2] = C[1] ^ rotl64(C[3], 1);
        D[3] = C[2] ^ rotl64(C[4], 1);
        D[4] = C[3] ^ rotl64(C[0], 1);

        state[0]  ^= D[0]; state[5]  ^= D[0]; state[10] ^= D[0];
        state[15] ^= D[0]; state[20] ^= D[0];
        state[1]  ^= D[1]; state[6]  ^= D[1]; state[11] ^= D[1];
        state[16] ^= D[1]; state[21] ^= D[1];
        state[2]  ^= D[2]; state[7]  ^= D[2]; state[12] ^= D[2];
        state[17] ^= D[2]; state[22] ^= D[2];
        state[3]  ^= D[3]; state[8]  ^= D[3]; state[13] ^= D[3];
        state[18] ^= D[3]; state[23] ^= D[3];
        state[4]  ^= D[4]; state[9]  ^= D[4]; state[14] ^= D[4];
        state[19] ^= D[4]; state[24] ^= D[4];

        /* Rho + Pi (combined) */
        B[0]  = state[0];
        B[10] = rotl64(state[1],  ROT[1]);
        B[20] = rotl64(state[2],  ROT[2]);
        B[5]  = rotl64(state[3],  ROT[3]);
        B[15] = rotl64(state[4],  ROT[4]);
        B[16] = rotl64(state[5],  ROT[5]);
        B[1]  = rotl64(state[6],  ROT[6]);
        B[11] = rotl64(state[7],  ROT[7]);
        B[21] = rotl64(state[8],  ROT[8]);
        B[6]  = rotl64(state[9],  ROT[9]);
        B[7]  = rotl64(state[10], ROT[10]);
        B[17] = rotl64(state[11], ROT[11]);
        B[2]  = rotl64(state[12], ROT[12]);
        B[12] = rotl64(state[13], ROT[13]);
        B[22] = rotl64(state[14], ROT[14]);
        B[23] = rotl64(state[15], ROT[15]);
        B[8]  = rotl64(state[16], ROT[16]);
        B[18] = rotl64(state[17], ROT[17]);
        B[3]  = rotl64(state[18], ROT[18]);
        B[13] = rotl64(state[19], ROT[19]);
        B[14] = rotl64(state[20], ROT[20]);
        B[24] = rotl64(state[21], ROT[21]);
        B[9]  = rotl64(state[22], ROT[22]);
        B[19] = rotl64(state[23], ROT[23]);
        B[4]  = rotl64(state[24], ROT[24]);

        /* Chi */
        {
            int i;
            for (i = 0; i < 25; i += 5) {
                state[i+0] = B[i+0] ^ (~B[i+1] & B[i+2]);
                state[i+1] = B[i+1] ^ (~B[i+2] & B[i+3]);
                state[i+2] = B[i+2] ^ (~B[i+3] & B[i+4]);
                state[i+3] = B[i+3] ^ (~B[i+4] & B[i+0]);
                state[i+4] = B[i+4] ^ (~B[i+0] & B[i+1]);
            }
        }

        /* Iota */
        state[0] ^= RC[round];
    }
}

/* ================================================================
 * Absorb / Finalize / Squeeze
 * ================================================================ */

void amni_keccak_init(amni_keccak_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
}

/* XOR buf_pos bytes of buf into state, then permute */
static void absorb_block(amni_keccak_ctx_t* ctx) {
    uint32_t i;
    uint8_t* st = (uint8_t*)ctx->state;
    for (i = 0; i < ctx->buf_pos; i++)
        st[i] ^= ctx->buf[i];
    keccak_f1600(ctx->state);
    ctx->buf_pos = 0;
}

void amni_keccak_absorb(amni_keccak_ctx_t* ctx, const uint8_t* data, uint32_t len) {
    uint32_t i;
    if (!ctx || ctx->finalized) return;

    for (i = 0; i < len; i++) {
        ctx->buf[ctx->buf_pos++] = data[i];
        if (ctx->buf_pos == AMNI_KECCAK_RATE_SHAKE256)
            absorb_block(ctx);
    }
}

void amni_keccak_finalize(amni_keccak_ctx_t* ctx) {
    uint8_t* st;
    if (!ctx || ctx->finalized) return;

    st = (uint8_t*)ctx->state;

    /* SHAKE-256 domain separation: 0x1F, then pad with 0x80 at end of rate */
    /* XOR what's in the buffer so far */
    {
        uint32_t i;
        for (i = 0; i < ctx->buf_pos; i++)
            st[i] ^= ctx->buf[i];
    }
    st[ctx->buf_pos] ^= 0x1F;  /* SHAKE domain separator */
    st[AMNI_KECCAK_RATE_SHAKE256 - 1] ^= 0x80;  /* padding */

    keccak_f1600(ctx->state);

    ctx->buf_pos = 0;
    ctx->finalized = 1;
}

void amni_keccak_squeeze(amni_keccak_ctx_t* ctx, uint8_t* out, uint32_t len) {
    uint32_t i;
    uint8_t* st;
    if (!ctx) return;

    /* Auto-finalize if not done yet */
    if (!ctx->finalized)
        amni_keccak_finalize(ctx);

    st = (uint8_t*)ctx->state;

    for (i = 0; i < len; i++) {
        if (ctx->buf_pos == AMNI_KECCAK_RATE_SHAKE256) {
            keccak_f1600(ctx->state);
            ctx->buf_pos = 0;
        }
        out[i] = st[ctx->buf_pos++];
    }
}

/* ================================================================
 * One-shot SHAKE-256
 * ================================================================ */

void amni_shake256(const uint8_t* data, uint32_t data_len,
                   uint8_t* out, uint32_t out_len) {
    amni_keccak_ctx_t ctx;
    amni_keccak_init(&ctx);
    amni_keccak_absorb(&ctx, data, data_len);
    amni_keccak_finalize(&ctx);
    amni_keccak_squeeze(&ctx, out, out_len);
}
