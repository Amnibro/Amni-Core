#include "amni_core/cohere_embed.h"
void amni_coh_init(amni_coh_t* c){ c->embeds=0u; c->total_tokens=0u; c->rejected_truncate=0u; }
uint32_t amni_coh_embed(amni_coh_t* c, uint32_t n_tokens){
  if(n_tokens>AMNI_COH_MAX_TOKENS){ ++c->rejected_truncate; return 0u; }
  c->total_tokens+=n_tokens; ++c->embeds; return 1u;
}
