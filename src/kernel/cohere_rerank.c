#include "amni_core/cohere_rerank.h"
void amni_cor_init(amni_cor_t* c, uint32_t allowed_version){ c->allowed_version=allowed_version; c->reranked=0u; c->rejected_model_version=0u; }
uint32_t amni_cor_rerank(amni_cor_t* c, uint32_t observed_version){
  return (observed_version==c->allowed_version) ? (++c->reranked, 1u) : (++c->rejected_model_version, 0u);
}
