#ifndef AMNI_CORE_ENTROPY_H
#define AMNI_CORE_ENTROPY_H
#include <stdint.h>
#include "amni_core/rng.h"
typedef struct{
    uint64_t last_tsc;
    uint64_t jitter_bits;
    uint64_t samples;
    uint64_t mixed;
}amni_entropy_ctx_t;
void amni_entropy_init(amni_entropy_ctx_t* ctx);
uint64_t amni_entropy_tsc(void);
uint32_t amni_entropy_collect_jitter(amni_entropy_ctx_t* ctx, uint32_t rounds);
int amni_entropy_feed_rng(amni_entropy_ctx_t* ctx, amni_rng_ctx_t* rng, uint32_t rounds);
#endif
