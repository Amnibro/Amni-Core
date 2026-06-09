#ifndef AMNI_CORE_RNG_H
#define AMNI_CORE_RNG_H
#include <stdint.h>
#include "amni_core/keccak.h"
#define AMNI_RNG_POOL_BYTES 64u
typedef struct{
    amni_keccak_ctx_t sponge;
    uint8_t pool[AMNI_RNG_POOL_BYTES];
    uint64_t entropy_added;
    uint64_t bytes_out;
    uint8_t seeded;
}amni_rng_ctx_t;
void amni_rng_init(amni_rng_ctx_t* ctx);
void amni_rng_add_entropy(amni_rng_ctx_t* ctx, const uint8_t* seed, uint32_t len);
int amni_rng_bytes(amni_rng_ctx_t* ctx, uint8_t* out, uint32_t len);
uint32_t amni_rng_u32(amni_rng_ctx_t* ctx);
uint64_t amni_rng_u64(amni_rng_ctx_t* ctx);
uint32_t amni_rng_range(amni_rng_ctx_t* ctx, uint32_t lo, uint32_t hi);
#endif
