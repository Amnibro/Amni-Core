#ifndef AMNI_CORE_JINA_RERANK_H
#define AMNI_CORE_JINA_RERANK_H
#include <stdint.h>
typedef struct { uint32_t min_score_x1e6; uint32_t accepted; uint32_t rejected_score_below; } amni_jnr_t;
void amni_jnr_init(amni_jnr_t* j, uint32_t min_score_x1e6);
uint32_t amni_jnr_score(amni_jnr_t* j, uint32_t observed_score_x1e6);
#endif
