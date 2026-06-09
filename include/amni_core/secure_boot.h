/*
 * Amni-Core OS -- Phase 16: Secure Boot Verification
 *
 * SHA-256 based image verification against a set of trusted key hashes.
 */

#ifndef AMNI_CORE_SECURE_BOOT_H
#define AMNI_CORE_SECURE_BOOT_H

#include <stdint.h>

#define AMNI_SECBOOT_HASH_SIZE  32u  /* SHA-256 / SHAKE-256 digest length */
#define AMNI_SECBOOT_MAX_KEYS    8u  /* maximum trusted keys  */
#define AMNI_SECBOOT_SHADOW_MAX 64u  /* max shadow seed length */

typedef struct {
    uint32_t id;
    uint8_t  hash[AMNI_SECBOOT_HASH_SIZE];  /* expected SHA-256 */
    uint8_t  shadow_hash[AMNI_SECBOOT_HASH_SIZE]; /* expected SHAKE-256 shadow */
    uint8_t  has_shadow;   /* 1 if shadow hash is set */
    uint8_t  trusted;
} amni_secboot_key_t;

typedef struct {
    amni_secboot_key_t keys[AMNI_SECBOOT_MAX_KEYS];
    uint32_t key_count;
    uint8_t  verified;
    uint8_t  shadow_verified;
    uint8_t  boot_hash[AMNI_SECBOOT_HASH_SIZE];
    uint8_t  boot_shadow_hash[AMNI_SECBOOT_HASH_SIZE];
    uint8_t  shadow_seed[AMNI_SECBOOT_SHADOW_MAX];
    uint32_t shadow_seed_len;
    uint32_t next_key_id;
} amni_secboot_ctx_t;

/* Initialise a secure-boot context (zeroes state, sets next_key_id = 1). */
void amni_secboot_init(amni_secboot_ctx_t* ctx);

/* Set the shadow seed used for SHAKE-256 dual verification. */
void amni_secboot_set_shadow_seed(amni_secboot_ctx_t* ctx,
                                  const uint8_t* seed, uint32_t seed_len);

/* Register a trusted key hash. Returns the assigned key id, or 0 on error. */
uint32_t amni_secboot_add_key(amni_secboot_ctx_t* ctx,
                              const uint8_t hash[AMNI_SECBOOT_HASH_SIZE]);

/* Register a trusted key with both SHA-256 hash and SHAKE-256 shadow hash. */
uint32_t amni_secboot_add_key_shadow(amni_secboot_ctx_t* ctx,
                                     const uint8_t hash[AMNI_SECBOOT_HASH_SIZE],
                                     const uint8_t shadow[AMNI_SECBOOT_HASH_SIZE]);

/*
 * Compute SHA-256 + SHAKE-256 of the boot image and compare against trusted keys.
 * Both hashes must match for shadow-enabled keys. Returns 1 if verified.
 */
int amni_secboot_verify_image(amni_secboot_ctx_t* ctx,
                              const uint8_t* image, uint32_t image_len);

/* Return 1 if the context has been successfully verified. */
int amni_secboot_is_verified(const amni_secboot_ctx_t* ctx);

/* Return 1 if shadow verification also passed. */
int amni_secboot_is_shadow_verified(const amni_secboot_ctx_t* ctx);

#endif /* AMNI_CORE_SECURE_BOOT_H */
