#ifndef AMNI_CORE_MXBAI_RERANK_H
#define AMNI_CORE_MXBAI_RERANK_H
#include <stdint.h>
typedef struct { uint32_t max_query_len; uint32_t reranked; uint32_t rejected_query_length; } amni_mxr_t;
void amni_mxr_init(amni_mxr_t* m, uint32_t max_query_len);
uint32_t amni_mxr_rerank(amni_mxr_t* m, uint32_t query_len);
#endif
