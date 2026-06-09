#ifndef AMNI_CORE_PYSERINI_H
#define AMNI_CORE_PYSERINI_H
#include <stdint.h>
typedef struct { uint32_t max_tokens; uint32_t queried; uint32_t rejected_token_count_exceeded; } amni_psr_t;
void amni_psr_init(amni_psr_t* p, uint32_t max_tokens);
uint32_t amni_psr_query(amni_psr_t* p, uint32_t token_count);
#endif
