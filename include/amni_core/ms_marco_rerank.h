#ifndef AMNI_CORE_MS_MARCO_RERANK_H
#define AMNI_CORE_MS_MARCO_RERANK_H
#include <stdint.h>
typedef struct { uint32_t pair_batch_cap; uint32_t reranked; uint32_t rejected_pair_batch_cap; } amni_msm_t;
void amni_msm_init(amni_msm_t* m, uint32_t pair_batch_cap);
uint32_t amni_msm_rerank(amni_msm_t* m, uint32_t pair_batch);
#endif
