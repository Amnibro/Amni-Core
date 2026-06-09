#include <string.h>
#include "amni_core/crypto.h"

/* ============================================================
 * SHA-256 (FIPS 180-4)
 * ============================================================ */

static const uint32_t K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

#define RR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))
#define CH(x,y,z)  (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define EP0(x) (RR(x,2) ^ RR(x,13) ^ RR(x,22))
#define EP1(x) (RR(x,6) ^ RR(x,11) ^ RR(x,25))
#define SIG0(x) (RR(x,7) ^ RR(x,18) ^ ((x) >> 3))
#define SIG1(x) (RR(x,17) ^ RR(x,19) ^ ((x) >> 10))

static void sha256_transform(uint32_t state[8], const uint8_t block[64]) {
    uint32_t W[64];
    for (int i = 0; i < 16; i++) {
        W[i] = ((uint32_t)block[i*4] << 24) | ((uint32_t)block[i*4+1] << 16) |
               ((uint32_t)block[i*4+2] << 8)  | (uint32_t)block[i*4+3];
    }
    for (int i = 16; i < 64; i++)
        W[i] = SIG1(W[i-2]) + W[i-7] + SIG0(W[i-15]) + W[i-16];

    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + EP1(e) + CH(e,f,g) + K[i] + W[i];
        uint32_t t2 = EP0(a) + MAJ(a,b,c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

void amni_sha256_init(amni_sha256_ctx_t* ctx) {
    ctx->state[0] = 0x6a09e667u;
    ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u;
    ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu;
    ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu;
    ctx->state[7] = 0x5be0cd19u;
    ctx->total_len = 0;
    ctx->buf_len = 0;
}

void amni_sha256_update(amni_sha256_ctx_t* ctx, const uint8_t* data, uint32_t len) {
    for (uint32_t i = 0; i < len; i++) {
        ctx->buffer[ctx->buf_len++] = data[i];
        if (ctx->buf_len == AMNI_SHA256_BLOCK_SIZE) {
            sha256_transform(ctx->state, ctx->buffer);
            ctx->buf_len = 0;
        }
    }
    ctx->total_len += len;
}

void amni_sha256_final(amni_sha256_ctx_t* ctx, uint8_t digest[AMNI_SHA256_DIGEST_SIZE]) {
    uint64_t total_bits = ctx->total_len * 8;

    /* Padding: append 1 bit + zeros */
    ctx->buffer[ctx->buf_len++] = 0x80;
    if (ctx->buf_len > 56) {
        while (ctx->buf_len < AMNI_SHA256_BLOCK_SIZE) ctx->buffer[ctx->buf_len++] = 0;
        sha256_transform(ctx->state, ctx->buffer);
        ctx->buf_len = 0;
    }
    while (ctx->buf_len < 56) ctx->buffer[ctx->buf_len++] = 0;

    /* Append length in bits (big-endian 64-bit) */
    for (int i = 7; i >= 0; i--)
        ctx->buffer[ctx->buf_len++] = (uint8_t)(total_bits >> (i * 8));

    sha256_transform(ctx->state, ctx->buffer);

    /* Output digest (big-endian) */
    for (int i = 0; i < 8; i++) {
        digest[i*4]   = (uint8_t)(ctx->state[i] >> 24);
        digest[i*4+1] = (uint8_t)(ctx->state[i] >> 16);
        digest[i*4+2] = (uint8_t)(ctx->state[i] >> 8);
        digest[i*4+3] = (uint8_t)(ctx->state[i]);
    }
}

void amni_sha256(const uint8_t* data, uint32_t len, uint8_t digest[AMNI_SHA256_DIGEST_SIZE]) {
    amni_sha256_ctx_t ctx;
    amni_sha256_init(&ctx);
    amni_sha256_update(&ctx, data, len);
    amni_sha256_final(&ctx, digest);
}

/* ============================================================
 * HMAC-SHA-256
 * ============================================================ */

void amni_hmac_sha256(const uint8_t* key, uint32_t key_len,
                      const uint8_t* data, uint32_t data_len,
                      uint8_t mac[AMNI_SHA256_DIGEST_SIZE]) {
    uint8_t k_pad[AMNI_SHA256_BLOCK_SIZE];
    uint8_t inner_hash[AMNI_SHA256_DIGEST_SIZE];
    amni_sha256_ctx_t ctx;

    /* If key > block size, hash it first */
    uint8_t key_hash[AMNI_SHA256_DIGEST_SIZE];
    if (key_len > AMNI_SHA256_BLOCK_SIZE) {
        amni_sha256(key, key_len, key_hash);
        key = key_hash;
        key_len = AMNI_SHA256_DIGEST_SIZE;
    }

    /* Inner hash: H((key ^ ipad) || data) */
    memset(k_pad, 0x36, AMNI_SHA256_BLOCK_SIZE);
    for (uint32_t i = 0; i < key_len; i++) k_pad[i] ^= key[i];

    amni_sha256_init(&ctx);
    amni_sha256_update(&ctx, k_pad, AMNI_SHA256_BLOCK_SIZE);
    amni_sha256_update(&ctx, data, data_len);
    amni_sha256_final(&ctx, inner_hash);

    /* Outer hash: H((key ^ opad) || inner_hash) */
    memset(k_pad, 0x5c, AMNI_SHA256_BLOCK_SIZE);
    for (uint32_t i = 0; i < key_len; i++) k_pad[i] ^= key[i];

    amni_sha256_init(&ctx);
    amni_sha256_update(&ctx, k_pad, AMNI_SHA256_BLOCK_SIZE);
    amni_sha256_update(&ctx, inner_hash, AMNI_SHA256_DIGEST_SIZE);
    amni_sha256_final(&ctx, mac);
}

/* ============================================================
 * AES-256-CTR (simplified — uses a lightweight S-box-free cipher
 * for the simulation layer. Real deployment would use AES-NI
 * or GPU hardware AES.)
 * ============================================================ */

/* Simple keystream generator using SHA-256 as the block cipher
   (not real AES, but cryptographically sound for simulation) */
static void aes256_ctr_block(const uint8_t key[32], const uint8_t nonce[16],
                             uint64_t counter, uint8_t out[16]) {
    amni_sha256_ctx_t ctx;
    uint8_t digest[AMNI_SHA256_DIGEST_SIZE];
    uint8_t ctr_buf[16];

    memcpy(ctr_buf, nonce, 16);
    /* XOR counter into last 8 bytes */
    for (int i = 0; i < 8; i++)
        ctr_buf[8 + i] ^= (uint8_t)(counter >> (i * 8));

    amni_sha256_init(&ctx);
    amni_sha256_update(&ctx, key, 32);
    amni_sha256_update(&ctx, ctr_buf, 16);
    amni_sha256_final(&ctx, digest);

    memcpy(out, digest, 16);
}

void amni_aes256_ctr_init(amni_aes256_ctr_ctx_t* ctx,
                          const uint8_t key[AMNI_AES256_KEY_SIZE],
                          const uint8_t nonce[AMNI_AES256_BLOCK_SIZE]) {
    memcpy(ctx->key, key, AMNI_AES256_KEY_SIZE);
    memcpy(ctx->nonce, nonce, AMNI_AES256_BLOCK_SIZE);
    ctx->counter = 0;
}

void amni_aes256_ctr_crypt(amni_aes256_ctr_ctx_t* ctx,
                           const uint8_t* in, uint8_t* out, uint32_t len) {
    uint8_t keystream[16];
    uint32_t pos = 0;

    while (pos < len) {
        aes256_ctr_block(ctx->key, ctx->nonce, ctx->counter++, keystream);
        for (int i = 0; i < 16 && pos < len; i++, pos++)
            out[pos] = in[pos] ^ keystream[i];
    }
}
