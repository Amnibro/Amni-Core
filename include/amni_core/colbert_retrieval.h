#ifndef AMNI_CORE_COLBERT_RETRIEVAL_H
#define AMNI_CORE_COLBERT_RETRIEVAL_H
#include <stdint.h>
typedef struct { uint32_t max_topk; uint32_t retrieved; uint32_t rejected_topk_exceeded; } amni_cbt_t;
void amni_cbt_init(amni_cbt_t* c, uint32_t max_topk);
uint32_t amni_cbt_query(amni_cbt_t* c, uint32_t k);
#endif
