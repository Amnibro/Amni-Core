#include "amni_core/colbert_retrieval.h"
void amni_cbt_init(amni_cbt_t* c, uint32_t max_topk){ c->max_topk=max_topk; c->retrieved=0u; c->rejected_topk_exceeded=0u; }
uint32_t amni_cbt_query(amni_cbt_t* c, uint32_t k){
  return (k>0u && k<=c->max_topk) ? (++c->retrieved, 1u) : (++c->rejected_topk_exceeded, 0u);
}
