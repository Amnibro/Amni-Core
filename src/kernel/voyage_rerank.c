#include "amni_core/voyage_rerank.h"
void amni_vor_init(amni_vor_t* v, uint32_t doc_cap){ v->doc_cap=doc_cap; v->reranked=0u; v->rejected_doc_cap=0u; }
uint32_t amni_vor_rerank(amni_vor_t* v, uint32_t doc_count){
  return (doc_count>0u && doc_count<=v->doc_cap) ? (++v->reranked, 1u) : (++v->rejected_doc_cap, 0u);
}
