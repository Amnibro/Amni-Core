#include "amni_core/mxbai_rerank.h"
void amni_mxr_init(amni_mxr_t* m, uint32_t max_query_len){ m->max_query_len=max_query_len; m->reranked=0u; m->rejected_query_length=0u; }
uint32_t amni_mxr_rerank(amni_mxr_t* m, uint32_t query_len){
  return (query_len>0u && query_len<=m->max_query_len) ? (++m->reranked, 1u) : (++m->rejected_query_length, 0u);
}
