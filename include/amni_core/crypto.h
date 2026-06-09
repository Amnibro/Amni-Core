#ifndef AMNI_CORE_CRYPTO_H
#define AMNI_CORE_CRYPTO_H
#include <stdint.h>

#define AMNI_SHA256_BLOCK_SIZE  64u
#define AMNI_SHA256_DIGEST_SIZE 32u
#define AMNI_AES256_KEY_SIZE    32u
#define AMNI_AES256_BLOCK_SIZE  16u

/* SHA-256 context */
typedef struct {
    uint32_t state[8];
    uint64_t total_len;
    uint8_t  buffer[AMNI_SHA256_BLOCK_SIZE];
    uint32_t buf_len;
} amni_sha256_ctx_t;

void amni_sha256_init(amni_sha256_ctx_t* ctx);
void amni_sha256_update(amni_sha256_ctx_t* ctx, const uint8_t* data, uint32_t len);
void amni_sha256_final(amni_sha256_ctx_t* ctx, uint8_t digest[AMNI_SHA256_DIGEST_SIZE]);

/* One-shot SHA-256 */
void amni_sha256(const uint8_t* data, uint32_t len, uint8_t digest[AMNI_SHA256_DIGEST_SIZE]);

/* HMAC-SHA-256 */
void amni_hmac_sha256(const uint8_t* key, uint32_t key_len,
                      const uint8_t* data, uint32_t data_len,
                      uint8_t mac[AMNI_SHA256_DIGEST_SIZE]);

/* AES-256-CTR */
typedef struct {
    uint8_t key[AMNI_AES256_KEY_SIZE];
    uint8_t nonce[AMNI_AES256_BLOCK_SIZE]; /* 16-byte IV/nonce */
    uint64_t counter;
} amni_aes256_ctr_ctx_t;

void amni_aes256_ctr_init(amni_aes256_ctr_ctx_t* ctx,
                          const uint8_t key[AMNI_AES256_KEY_SIZE],
                          const uint8_t nonce[AMNI_AES256_BLOCK_SIZE]);
void amni_aes256_ctr_crypt(amni_aes256_ctr_ctx_t* ctx,
                           const uint8_t* in, uint8_t* out, uint32_t len);

#endif
