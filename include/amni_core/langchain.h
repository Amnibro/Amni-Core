#ifndef AMNI_CORE_LANGCHAIN_H
#define AMNI_CORE_LANGCHAIN_H
#include <stdint.h>
#define AMNI_LC_MAX_CHAINS 16u
#define AMNI_LC_MAX_DEPTH 8u
typedef struct { uint32_t depth; uint32_t finished; } amni_lc_chain_t;
typedef struct { amni_lc_chain_t chains[AMNI_LC_MAX_CHAINS]; uint32_t n_chains; uint32_t steps_total; uint32_t rejected_chain_too_deep; } amni_lc_t;
void amni_lc_init(amni_lc_t*);
uint32_t amni_lc_create(amni_lc_t*);
uint32_t amni_lc_step(amni_lc_t*, uint32_t);
uint32_t amni_lc_finalize(amni_lc_t*, uint32_t);
#endif
