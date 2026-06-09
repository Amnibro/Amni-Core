/*
 * Amni-Core OS -- Phase 16: Address Space Layout Randomisation (ASLR)
 *
 * Lightweight xorshift64-based PRNG for randomising virtual-address layouts.
 */

#ifndef AMNI_CORE_ASLR_H
#define AMNI_CORE_ASLR_H

#include <stdint.h>
#include "amni_core/keccak.h"

typedef struct {
    uint64_t seed;
    uint64_t counter;
    amni_keccak_ctx_t sponge;  /* Keccak PRNG for quantum-safe entropy */
    uint8_t  keccak_ready;
} amni_aslr_ctx_t;

/* Initialise the ASLR context with a given seed (0 selects a default). */
void amni_aslr_init(amni_aslr_ctx_t* ctx, uint64_t seed);

/*
 * Return a randomised base address within [min_addr, max_addr),
 * aligned down to the given power-of-two alignment.
 */
uint64_t amni_aslr_randomize_base(amni_aslr_ctx_t* ctx, uint64_t min_addr,
                                   uint64_t max_addr, uint32_t alignment);

/*
 * Return a randomised stack pointer by subtracting a random offset
 * (up to max_offset bytes) from stack_top.
 */
uint64_t amni_aslr_randomize_stack(amni_aslr_ctx_t* ctx, uint64_t stack_top,
                                    uint32_t max_offset);

/* Return 32 bits of entropy from the PRNG. */
uint32_t amni_aslr_get_entropy(amni_aslr_ctx_t* ctx);

#endif /* AMNI_CORE_ASLR_H */
