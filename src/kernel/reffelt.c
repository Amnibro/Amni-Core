/*
 * Amni-Core OS -- Reffelt-256 SPN Block Cipher
 *
 * Ported from amni-crypt (reffelt_core.cpp). 16-round SPN with:
 *   - AES-derived S-box (256 entries)
 *   - T-table MDS transform (S-box + MixColumns merged)
 *   - SHAKE-256 shadow stream (per-round XOR)
 *   - Row shift diffusion (grid-based)
 *   - Lane mixing (16-element cross-group diffusion)
 *
 * Block = 256 bytes = 8x8 grid of 4-byte tuples.
 * Shadow derived from SHAKE-256 sponge keyed by cipher key.
 */

#include "amni_core/reffelt.h"
#include <string.h>

/* ================================================================
 * S-box and Inverse S-box (from amni-crypt reffelt_tables.h)
 * AES Rijndael S-box
 * ================================================================ */

static const uint8_t SBOX[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t ISBOX[256] = {
    0x52,0x09,0x6a,0xd5,0x30,0x36,0xa5,0x38,0xbf,0x40,0xa3,0x9e,0x81,0xf3,0xd7,0xfb,
    0x7c,0xe3,0x39,0x82,0x9b,0x2f,0xff,0x87,0x34,0x8e,0x43,0x44,0xc4,0xde,0xe9,0xcb,
    0x54,0x7b,0x94,0x32,0xa6,0xc2,0x23,0x3d,0xee,0x4c,0x95,0x0b,0x42,0xfa,0xc3,0x4e,
    0x08,0x2e,0xa1,0x66,0x28,0xd9,0x24,0xb2,0x76,0x5b,0xa2,0x49,0x6d,0x8b,0xd1,0x25,
    0x72,0xf8,0xf6,0x64,0x86,0x68,0x98,0x16,0xd4,0xa4,0x5c,0xcc,0x5d,0x65,0xb6,0x92,
    0x6c,0x70,0x48,0x50,0xfd,0xed,0xb9,0xda,0x5e,0x15,0x46,0x57,0xa7,0x8d,0x9d,0x84,
    0x90,0xd8,0xab,0x00,0x8c,0xbc,0xd3,0x0a,0xf7,0xe4,0x58,0x05,0xb8,0xb3,0x45,0x06,
    0xd0,0x2c,0x1e,0x8f,0xca,0x3f,0x0f,0x02,0xc1,0xaf,0xbd,0x03,0x01,0x13,0x8a,0x6b,
    0x3a,0x91,0x11,0x41,0x4f,0x67,0xdc,0xea,0x97,0xf2,0xcf,0xce,0xf0,0xb4,0xe6,0x73,
    0x96,0xac,0x74,0x22,0xe7,0xad,0x35,0x85,0xe2,0xf9,0x37,0xe8,0x1c,0x75,0xdf,0x6e,
    0x47,0xf1,0x1a,0x71,0x1d,0x29,0xc5,0x89,0x6f,0xb7,0x62,0x0e,0xaa,0x18,0xbe,0x1b,
    0xfc,0x56,0x3e,0x4b,0xc6,0xd2,0x79,0x20,0x9a,0xdb,0xc0,0xfe,0x78,0xcd,0x5a,0xf4,
    0x1f,0xdd,0xa8,0x33,0x88,0x07,0xc7,0x31,0xb1,0x12,0x10,0x59,0x27,0x80,0xec,0x5f,
    0x60,0x51,0x7f,0xa9,0x19,0xb5,0x4a,0x0d,0x2d,0xe5,0x7a,0x9f,0x93,0xc9,0x9c,0xef,
    0xa0,0xe0,0x3b,0x4d,0xae,0x2a,0xf5,0xb0,0xc8,0xeb,0xbb,0x3c,0x83,0x53,0x99,0x61,
    0x17,0x2b,0x04,0x7e,0xba,0x77,0xd6,0x26,0xe1,0x69,0x14,0x63,0x55,0x21,0x0c,0x7d
};

/* ================================================================
 * GF(2^8) arithmetic and T-table generation
 * ================================================================ */

/* Multiply in GF(2^8) with irreducible polynomial x^8 + x^4 + x^3 + x + 1 */
static uint8_t gf_mul(uint8_t a, uint8_t b) {
    uint8_t r = 0;
    while (b) {
        if (b & 1) r ^= a;
        if (a & 0x80) a = (uint8_t)((a << 1) ^ 0x1B);
        else a <<= 1;
        b >>= 1;
    }
    return r;
}

/* AES MDS matrix for MixColumns */
static const uint8_t MDS[4][4] = {
    {2, 3, 1, 1},
    {1, 2, 3, 1},
    {1, 1, 2, 3},
    {3, 1, 1, 2}
};

/* Inverse MDS matrix */
static const uint8_t IMDS[4][4] = {
    {14, 11, 13,  9},
    { 9, 14, 11, 13},
    {13,  9, 14, 11},
    {11, 13,  9, 14}
};

/* T-tables: TE[out_row][in_col][val] = gf_mul(MDS[out][col], sbox[val])
 * TD[out_row][in_col][val] = gf_mul(IMDS[out][col], val)  (no sbox, applied after) */
static uint8_t TE[4][4][256];
static uint8_t TD[4][4][256];
static int tables_ready = 0;

static void generate_tables(void) {
    int out, col, val;
    if (tables_ready) return;
    for (out = 0; out < 4; out++) {
        for (col = 0; col < 4; col++) {
            for (val = 0; val < 256; val++) {
                TE[out][col][val] = gf_mul(MDS[out][col], SBOX[val]);
                TD[out][col][val] = gf_mul(IMDS[out][col], (uint8_t)val);
            }
        }
    }
    tables_ready = 1;
}

/* ================================================================
 * Internal round operations
 * ================================================================ */

#define W AMNI_REFFELT_GRID_W   /* 8 */
#define H AMNI_REFFELT_GRID_H   /* 8 */
#define NPIX (W * H)             /* 64 four-byte tuples = 256 bytes */

/* T-table transform: each 4-byte group through MDS+Sbox */
static void ttable_forward(uint8_t* block) {
    int p;
    for (p = 0; p < NPIX; p++) {
        uint8_t* px = &block[p * 4];
        uint8_t s0 = px[0], s1 = px[1], s2 = px[2], s3 = px[3];
        px[0] = TE[0][0][s0] ^ TE[0][1][s1] ^ TE[0][2][s2] ^ TE[0][3][s3];
        px[1] = TE[1][0][s0] ^ TE[1][1][s1] ^ TE[1][2][s2] ^ TE[1][3][s3];
        px[2] = TE[2][0][s0] ^ TE[2][1][s1] ^ TE[2][2][s2] ^ TE[2][3][s3];
        px[3] = TE[3][0][s0] ^ TE[3][1][s1] ^ TE[3][2][s2] ^ TE[3][3][s3];
    }
}

/* Inverse T-table transform (InvMixColumns only, no InvSubBytes) */
static void ttable_inverse(uint8_t* block) {
    int p;
    for (p = 0; p < NPIX; p++) {
        uint8_t* px = &block[p * 4];
        uint8_t x0 = px[0], x1 = px[1], x2 = px[2], x3 = px[3];
        px[0] = TD[0][0][x0] ^ TD[0][1][x1] ^ TD[0][2][x2] ^ TD[0][3][x3];
        px[1] = TD[1][0][x0] ^ TD[1][1][x1] ^ TD[1][2][x2] ^ TD[1][3][x3];
        px[2] = TD[2][0][x0] ^ TD[2][1][x1] ^ TD[2][2][x2] ^ TD[2][3][x3];
        px[3] = TD[3][0][x0] ^ TD[3][1][x1] ^ TD[3][2][x2] ^ TD[3][3][x3];
    }
}

/* Shadow XOR: XOR 256-byte shadow into block */
static void shadow_xor(uint8_t* block, const uint8_t* shadow) {
    int i;
    for (i = 0; i < AMNI_REFFELT_BLOCK_SIZE; i++)
        block[i] ^= shadow[i];
}

/* Row shift left: treat block as H rows of W tuples (each 4 bytes) */
static void row_shift_left(uint8_t* block, int round) {
    uint8_t tmp[W * 4];
    int y, x, c;
    for (y = 0; y < H; y++) {
        int s_amt = (y * (round + 1)) % W;
        if (s_amt == 0) continue;
        uint8_t* row = &block[y * W * 4];
        for (x = 0; x < W; x++) {
            int src = (x + s_amt) % W;
            for (c = 0; c < 4; c++)
                tmp[x * 4 + c] = row[src * 4 + c];
        }
        memcpy(row, tmp, W * 4);
    }
}

/* Row shift right (inverse of left) */
static void row_shift_right(uint8_t* block, int round) {
    uint8_t tmp[W * 4];
    int y, x, c;
    for (y = 0; y < H; y++) {
        int s_amt = (y * (round + 1)) % W;
        if (s_amt == 0) continue;
        uint8_t* row = &block[y * W * 4];
        for (x = 0; x < W; x++) {
            int src = ((x - s_amt) % W + W) % W;
            for (c = 0; c < 4; c++)
                tmp[x * 4 + c] = row[src * 4 + c];
        }
        memcpy(row, tmp, W * 4);
    }
}

/* Lane mixing: XOR cascade across 4-byte tuples within each 16-tuple group.
 * Forward cascade: each tuple XORs with its predecessor, propagating
 * influence across the group (diffusion). Trivially invertible. */
static void lane_mix_forward(uint8_t* block) {
    int g, num_groups = NPIX / 16;
    for (g = 0; g < num_groups; g++) {
        uint8_t* grp = &block[g * 16 * 4];
        int i, c;
        for (i = 1; i < 16; i++)
            for (c = 0; c < 4; c++)
                grp[i * 4 + c] ^= grp[(i - 1) * 4 + c];
    }
}

/* Inverse lane mixing: reverse XOR cascade undoes the forward pass. */
static void lane_mix_inverse(uint8_t* block) {
    int g, num_groups = NPIX / 16;
    for (g = 0; g < num_groups; g++) {
        uint8_t* grp = &block[g * 16 * 4];
        int i, c;
        for (i = 15; i >= 1; i--)
            for (c = 0; c < 4; c++)
                grp[i * 4 + c] ^= grp[(i - 1) * 4 + c];
    }
}

/* ================================================================
 * Shadow stream: SHAKE-256 derived per-round shadows
 * ================================================================ */

static void derive_shadows(amni_keccak_ctx_t* sponge,
                           uint8_t shadows[][AMNI_REFFELT_BLOCK_SIZE]) {
    int r;
    for (r = 0; r < (int)AMNI_REFFELT_ROUNDS; r++)
        amni_keccak_squeeze(sponge, shadows[r], AMNI_REFFELT_BLOCK_SIZE);
}

/* ================================================================
 * Public API
 * ================================================================ */

void amni_reffelt_init(amni_reffelt_ctx_t* ctx,
                       const uint8_t key[AMNI_REFFELT_KEY_SIZE]) {
    generate_tables();
    memset(ctx, 0, sizeof(*ctx));
    memcpy(ctx->key, key, AMNI_REFFELT_KEY_SIZE);

    /* Set up SHAKE-256 sponge keyed by the cipher key */
    amni_keccak_init(&ctx->shadow_sponge);
    amni_keccak_absorb(&ctx->shadow_sponge, key, AMNI_REFFELT_KEY_SIZE);
    amni_keccak_finalize(&ctx->shadow_sponge);
}

void amni_reffelt_encrypt(amni_reffelt_ctx_t* ctx,
                          const uint8_t* in, uint8_t* out, uint32_t len) {
    uint32_t off;
    uint8_t shadows[AMNI_REFFELT_ROUNDS][AMNI_REFFELT_BLOCK_SIZE];
    int r;

    if (!ctx || !in || !out || len == 0) return;

    for (off = 0; off < len; off += AMNI_REFFELT_BLOCK_SIZE) {
        uint32_t chunk = len - off;
        if (chunk > AMNI_REFFELT_BLOCK_SIZE) chunk = AMNI_REFFELT_BLOCK_SIZE;

        /* Copy input to output buffer */
        if (in != out)
            memcpy(out + off, in + off, chunk);

        /* Pad short final block with zeros */
        if (chunk < AMNI_REFFELT_BLOCK_SIZE)
            memset(out + off + chunk, 0, AMNI_REFFELT_BLOCK_SIZE - chunk);

        /* Derive per-round shadows from sponge */
        derive_shadows(&ctx->shadow_sponge, shadows);

        /* 16 rounds of SPN */
        for (r = 0; r < (int)AMNI_REFFELT_ROUNDS; r++) {
            ttable_forward(out + off);
            shadow_xor(out + off, shadows[r]);
            row_shift_left(out + off, r);
            lane_mix_forward(out + off);
        }

        ctx->block_count++;
    }
}

void amni_reffelt_decrypt(amni_reffelt_ctx_t* ctx,
                          const uint8_t* in, uint8_t* out, uint32_t len) {
    uint32_t off;
    uint8_t shadows[AMNI_REFFELT_ROUNDS][AMNI_REFFELT_BLOCK_SIZE];
    int r;

    if (!ctx || !in || !out || len == 0) return;

    for (off = 0; off < len; off += AMNI_REFFELT_BLOCK_SIZE) {
        uint32_t chunk = len - off;
        if (chunk > AMNI_REFFELT_BLOCK_SIZE) chunk = AMNI_REFFELT_BLOCK_SIZE;

        /* Copy input to output buffer */
        if (in != out)
            memcpy(out + off, in + off, chunk);

        /* Derive same per-round shadows (deterministic from sponge state) */
        derive_shadows(&ctx->shadow_sponge, shadows);

        /* Reverse 16 rounds */
        for (r = (int)AMNI_REFFELT_ROUNDS - 1; r >= 0; r--) {
            lane_mix_inverse(out + off);
            row_shift_right(out + off, r);
            shadow_xor(out + off, shadows[r]);
            ttable_inverse(out + off);

            /* Apply inverse S-box after inverse T-table */
            {
                int i;
                for (i = 0; i < AMNI_REFFELT_BLOCK_SIZE; i++)
                    out[off + i] = ISBOX[out[off + i]];
            }
        }

        ctx->block_count++;
    }
}
