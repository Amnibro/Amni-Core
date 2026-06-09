#include "amni_core/griptape.h"
void amni_grt_init(amni_grt_t* g){ g->n=0u; g->invoked=0u; g->rejected_signature_mismatch=0u; }
uint32_t amni_grt_register(amni_grt_t* g, uint32_t tool_id, uint32_t signature_hash){
  if(g->n>=AMNI_GRT_MAX) return 0u;
  g->t[g->n].tool_id=tool_id; g->t[g->n].signature_hash=signature_hash; ++g->n; return 1u;
}
uint32_t amni_grt_invoke(amni_grt_t* g, uint32_t tool_id, uint32_t observed_sig){
  for(uint32_t i=0u;i<g->n;++i){
    if(g->t[i].tool_id==tool_id){
      return (g->t[i].signature_hash==observed_sig) ? (++g->invoked, 1u) : (++g->rejected_signature_mismatch, 0u);
    }
  }
  ++g->rejected_signature_mismatch; return 0u;
}
