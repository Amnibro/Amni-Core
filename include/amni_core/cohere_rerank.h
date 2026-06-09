#ifndef AMNI_CORE_COHERE_RERANK_H
#define AMNI_CORE_COHERE_RERANK_H
#include <stdint.h>
typedef struct { uint32_t allowed_version; uint32_t reranked; uint32_t rejected_model_version; } amni_cor_t;
void amni_cor_init(amni_cor_t* c, uint32_t allowed_version);
uint32_t amni_cor_rerank(amni_cor_t* c, uint32_t observed_version);
#endif
