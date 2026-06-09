#include "amni_core/pyserini.h"
void amni_psr_init(amni_psr_t* p, uint32_t max_tokens){ p->max_tokens=max_tokens; p->queried=0u; p->rejected_token_count_exceeded=0u; }
uint32_t amni_psr_query(amni_psr_t* p, uint32_t token_count){
  return (token_count>0u && token_count<=p->max_tokens) ? (++p->queried, 1u) : (++p->rejected_token_count_exceeded, 0u);
}
