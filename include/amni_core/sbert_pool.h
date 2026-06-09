#ifndef AMNI_CORE_SBERT_POOL_H
#define AMNI_CORE_SBERT_POOL_H
#include <stdint.h>
#define AMNI_SBP_MEAN 0u
#define AMNI_SBP_CLS 1u
#define AMNI_SBP_MAX_TOK 2u
#define AMNI_SBP_N_STRATS 3u
typedef struct { uint32_t pools[AMNI_SBP_N_STRATS]; uint32_t total; uint32_t rejected_invalid_strategy; } amni_sbp_t;
void amni_sbp_init(amni_sbp_t*);
uint32_t amni_sbp_pool(amni_sbp_t*, uint32_t);
#endif
