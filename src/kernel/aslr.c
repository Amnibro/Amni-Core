/*
 * Amni-Core OS -- Phase 16: Address Space Layout Randomisation (implementation)
 */

#include "amni_core/aslr.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Public API — now backed by Keccak sponge PRNG                      */
/* ------------------------------------------------------------------ */

void amni_aslr_init(amni_aslr_ctx_t* ctx, uint64_t seed)
{
    uint8_t seed_bytes[8];
    int i;

    if (!ctx) {
        return;
    }

    ctx->seed    = (seed != 0) ? seed : 0xDEADBEEFu;
    ctx->counter = 0;

    /* Seed the Keccak sponge with the 64-bit seed */
    for (i = 0; i < 8; i++)
        seed_bytes[i] = (uint8_t)(ctx->seed >> (i * 8));

    amni_keccak_init(&ctx->sponge);
    amni_keccak_absorb(&ctx->sponge, seed_bytes, 8);
    amni_keccak_finalize(&ctx->sponge);
    ctx->keccak_ready = 1;
}

uint32_t amni_aslr_get_entropy(amni_aslr_ctx_t* ctx)
{
    uint8_t buf[4];
    uint32_t val;

    if (!ctx) {
        return 0;
    }

    /* Squeeze 4 bytes from the Keccak sponge */
    amni_keccak_squeeze(&ctx->sponge, buf, 4);
    val = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) |
          ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);

    ctx->counter++;
    return val;
}

uint64_t amni_aslr_randomize_base(amni_aslr_ctx_t* ctx, uint64_t min_addr,
                                   uint64_t max_addr, uint32_t alignment)
{
    uint64_t range, raw, align;
    uint8_t buf[8];
    uint64_t entropy;
    int i;

    if (!ctx || max_addr <= min_addr) {
        return min_addr;
    }

    align = (alignment == 0) ? 1u : (uint64_t)alignment;

    /* Squeeze 8 bytes from Keccak for full 64-bit entropy */
    amni_keccak_squeeze(&ctx->sponge, buf, 8);
    entropy = 0;
    for (i = 0; i < 8; i++)
        entropy |= (uint64_t)buf[i] << (i * 8);
    ctx->counter++;

    range = max_addr - min_addr;
    raw   = min_addr + (entropy % range);

    /* Align down to the requested boundary. */
    return raw & ~(align - 1);
}

uint64_t amni_aslr_randomize_stack(amni_aslr_ctx_t* ctx, uint64_t stack_top,
                                    uint32_t max_offset)
{
    uint32_t entropy;
    uint32_t offset;

    if (!ctx) {
        return stack_top;
    }

    if (max_offset == 0) {
        return stack_top;
    }

    entropy = amni_aslr_get_entropy(ctx);
    offset  = entropy % max_offset;

    return stack_top - offset;
}
