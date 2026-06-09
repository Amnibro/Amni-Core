#ifndef AMNI_CORE_BGE_RERANK_H
#define AMNI_CORE_BGE_RERANK_H
#include <stdint.h>
#define AMNI_BGE_MAX_PAIRS 32u
typedef struct { uint32_t doc_id; uint32_t score; } amni_bge_pair_t;
typedef struct { amni_bge_pair_t pairs[AMNI_BGE_MAX_PAIRS]; uint32_t n_pairs; uint32_t threshold; uint32_t accepted; uint32_t rejected_below_threshold; } amni_bge_t;
void amni_bge_init(amni_bge_t*, uint32_t);
uint32_t amni_bge_score(amni_bge_t*, uint32_t, uint32_t);
#endif
