#include "amni_core/garage.h"
void amni_grg_init(amni_grg_t* g){ g->n=0u; g->replicated=0u; g->rejected_rf_unmet=0u; }
uint32_t amni_grg_add(amni_grg_t* g, uint32_t zone_id, uint32_t rf){
  if(g->n>=AMNI_GRG_MAX) return 0u;
  g->z[g->n].zone_id=zone_id; g->z[g->n].rf=rf; ++g->n; return 1u;
}
uint32_t amni_grg_replicate(amni_grg_t* g, uint32_t zone_id, uint32_t actual_copies){
  for(uint32_t i=0u;i<g->n;++i){
    if(g->z[i].zone_id==zone_id){
      return (actual_copies>=g->z[i].rf) ? (++g->replicated, 1u) : (++g->rejected_rf_unmet, 0u);
    }
  }
  ++g->rejected_rf_unmet; return 0u;
}
