#include "amni_core/langchain.h"
void amni_lc_init(amni_lc_t* l){ l->n_chains=0u; l->steps_total=0u; l->rejected_chain_too_deep=0u; }
uint32_t amni_lc_create(amni_lc_t* l){
  if(l->n_chains>=AMNI_LC_MAX_CHAINS) return 0u;
  amni_lc_chain_t* c=&l->chains[l->n_chains++]; c->depth=0u; c->finished=0u; return 1u;
}
uint32_t amni_lc_step(amni_lc_t* l, uint32_t cix){
  if(cix>=l->n_chains) return 0u; amni_lc_chain_t* c=&l->chains[cix];
  if(c->depth>=AMNI_LC_MAX_DEPTH){ ++l->rejected_chain_too_deep; return 0u; }
  ++c->depth; ++l->steps_total; return 1u;
}
uint32_t amni_lc_finalize(amni_lc_t* l, uint32_t cix){
  if(cix>=l->n_chains) return 0u; l->chains[cix].finished=1u; return 1u;
}
