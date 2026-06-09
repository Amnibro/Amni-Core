#include "amni_core/guardrails_ai.h"
void amni_gra_init(amni_gra_t* g){ g->n=0u; g->passed=0u; g->rejected_validator_hash=0u; }
uint32_t amni_gra_register(amni_gra_t* g, uint32_t validator_id, uint32_t validator_hash){
  if(g->n>=AMNI_GRA_MAX) return 0u;
  g->v[g->n].validator_id=validator_id; g->v[g->n].validator_hash=validator_hash; ++g->n; return 1u;
}
uint32_t amni_gra_validate(amni_gra_t* g, uint32_t validator_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<g->n;++i){
    if(g->v[i].validator_id==validator_id){
      return (g->v[i].validator_hash==observed_hash) ? (++g->passed, 1u) : (++g->rejected_validator_hash, 0u);
    }
  }
  ++g->rejected_validator_hash; return 0u;
}
