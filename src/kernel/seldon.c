#include "amni_core/seldon.h"
void amni_sld_init(amni_sld_t* s){ s->n=0u; s->configured=0u; s->rejected_split_not_100=0u; }
uint32_t amni_sld_configure(amni_sld_t* s, uint32_t dep_id, uint32_t split_a, uint32_t split_b){
  if(s->n>=AMNI_SLD_MAX){ ++s->rejected_split_not_100; return 0u; }
  if((split_a+split_b)!=100u){ ++s->rejected_split_not_100; return 0u; }
  s->d[s->n].dep_id=dep_id; s->d[s->n].split_a=split_a; s->d[s->n].split_b=split_b; ++s->n; ++s->configured; return 1u;
}
