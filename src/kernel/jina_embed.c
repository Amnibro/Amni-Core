#include "amni_core/jina_embed.h"
void amni_jna_init(amni_jna_t* j, uint32_t max_tokens){ j->max_tokens=max_tokens; j->embedded=0u; j->rejected_token_cap=0u; }
uint32_t amni_jna_embed(amni_jna_t* j, uint32_t token_count){
  return (token_count>0u && token_count<=j->max_tokens) ? (++j->embedded, 1u) : (++j->rejected_token_cap, 0u);
}
