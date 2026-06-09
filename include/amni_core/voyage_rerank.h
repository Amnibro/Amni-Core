#ifndef AMNI_CORE_VOYAGE_RERANK_H
#define AMNI_CORE_VOYAGE_RERANK_H
#include <stdint.h>
typedef struct { uint32_t doc_cap; uint32_t reranked; uint32_t rejected_doc_cap; } amni_vor_t;
void amni_vor_init(amni_vor_t* v, uint32_t doc_cap);
uint32_t amni_vor_rerank(amni_vor_t* v, uint32_t doc_count);
#endif
