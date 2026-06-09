#include "amni_core/ms_marco_rerank.h"
void amni_msm_init(amni_msm_t* m, uint32_t pair_batch_cap){ m->pair_batch_cap=pair_batch_cap; m->reranked=0u; m->rejected_pair_batch_cap=0u; }
uint32_t amni_msm_rerank(amni_msm_t* m, uint32_t pair_batch){
  return (pair_batch>0u && pair_batch<=m->pair_batch_cap) ? (++m->reranked, 1u) : (++m->rejected_pair_batch_cap, 0u);
}
