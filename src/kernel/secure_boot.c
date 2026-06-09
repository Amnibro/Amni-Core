/*
 * Amni-Core OS -- Phase 16: Secure Boot Verification (implementation)
 */

#include <string.h>
#include "amni_core/secure_boot.h"
#include "amni_core/crypto.h"
#include "amni_core/keccak.h"

/* ------------------------------------------------------------------ */
/*  Initialisation                                                     */
/* ------------------------------------------------------------------ */

void amni_secboot_init(amni_secboot_ctx_t* ctx)
{
    if (!ctx) {
        return;
    }

    memset(ctx, 0, sizeof(*ctx));
    ctx->next_key_id = 1;
}

/* ------------------------------------------------------------------ */
/*  Shadow seed                                                        */
/* ------------------------------------------------------------------ */

void amni_secboot_set_shadow_seed(amni_secboot_ctx_t* ctx,
                                  const uint8_t* seed, uint32_t seed_len)
{
    if (!ctx || !seed || seed_len == 0) return;
    if (seed_len > AMNI_SECBOOT_SHADOW_MAX) seed_len = AMNI_SECBOOT_SHADOW_MAX;
    memcpy(ctx->shadow_seed, seed, seed_len);
    ctx->shadow_seed_len = seed_len;
}

/* ------------------------------------------------------------------ */
/*  Key management                                                     */
/* ------------------------------------------------------------------ */

uint32_t amni_secboot_add_key(amni_secboot_ctx_t* ctx,
                              const uint8_t hash[AMNI_SECBOOT_HASH_SIZE])
{
    uint32_t id;

    if (!ctx || !hash) {
        return 0;
    }

    if (ctx->key_count >= AMNI_SECBOOT_MAX_KEYS) {
        return 0;
    }

    id = ctx->next_key_id++;

    amni_secboot_key_t* key = &ctx->keys[ctx->key_count];
    key->id      = id;
    key->trusted = 1;
    key->has_shadow = 0;
    memcpy(key->hash, hash, AMNI_SECBOOT_HASH_SIZE);

    ctx->key_count++;
    return id;
}

uint32_t amni_secboot_add_key_shadow(amni_secboot_ctx_t* ctx,
                                     const uint8_t hash[AMNI_SECBOOT_HASH_SIZE],
                                     const uint8_t shadow[AMNI_SECBOOT_HASH_SIZE])
{
    uint32_t id;

    if (!ctx || !hash || !shadow) {
        return 0;
    }

    if (ctx->key_count >= AMNI_SECBOOT_MAX_KEYS) {
        return 0;
    }

    id = ctx->next_key_id++;

    amni_secboot_key_t* key = &ctx->keys[ctx->key_count];
    key->id      = id;
    key->trusted = 1;
    key->has_shadow = 1;
    memcpy(key->hash, hash, AMNI_SECBOOT_HASH_SIZE);
    memcpy(key->shadow_hash, shadow, AMNI_SECBOOT_HASH_SIZE);

    ctx->key_count++;
    return id;
}

/* ------------------------------------------------------------------ */
/*  Image verification (dual: SHA-256 + SHAKE-256 shadow)              */
/* ------------------------------------------------------------------ */

int amni_secboot_verify_image(amni_secboot_ctx_t* ctx,
                              const uint8_t* image, uint32_t image_len)
{
    uint32_t i;

    if (!ctx || !image || image_len == 0) {
        if (ctx) {
            ctx->verified = 0;
            ctx->shadow_verified = 0;
        }
        return 0;
    }

    /* Compute SHA-256 of the boot image. */
    amni_sha256(image, image_len, ctx->boot_hash);

    /* Compute SHAKE-256(image || shadow_seed) for shadow verification */
    {
        amni_keccak_ctx_t kctx;
        amni_keccak_init(&kctx);
        amni_keccak_absorb(&kctx, image, image_len);
        if (ctx->shadow_seed_len > 0)
            amni_keccak_absorb(&kctx, ctx->shadow_seed, ctx->shadow_seed_len);
        amni_keccak_finalize(&kctx);
        amni_keccak_squeeze(&kctx, ctx->boot_shadow_hash, AMNI_SECBOOT_HASH_SIZE);
    }

    /* Compare against every trusted key. */
    for (i = 0; i < ctx->key_count; i++) {
        if (!ctx->keys[i].trusted) {
            continue;
        }
        if (memcmp(ctx->boot_hash, ctx->keys[i].hash,
                   AMNI_SECBOOT_HASH_SIZE) == 0) {
            ctx->verified = 1;

            /* If key has shadow hash, verify that too */
            if (ctx->keys[i].has_shadow) {
                if (memcmp(ctx->boot_shadow_hash, ctx->keys[i].shadow_hash,
                           AMNI_SECBOOT_HASH_SIZE) == 0) {
                    ctx->shadow_verified = 1;
                } else {
                    ctx->shadow_verified = 0;
                }
            } else {
                ctx->shadow_verified = 1; /* No shadow required */
            }
            return 1;
        }
    }

    ctx->verified = 0;
    ctx->shadow_verified = 0;
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Query                                                              */
/* ------------------------------------------------------------------ */

int amni_secboot_is_verified(const amni_secboot_ctx_t* ctx)
{
    if (!ctx) {
        return 0;
    }
    return ctx->verified;
}

int amni_secboot_is_shadow_verified(const amni_secboot_ctx_t* ctx)
{
    if (!ctx) {
        return 0;
    }
    return ctx->shadow_verified;
}
