#include "amni_core/bentoml.h"
void amni_bml_init(amni_bml_t* b){ b->n=0u; b->invoked=0u; b->rejected_api_incompat=0u; }
uint32_t amni_bml_deploy(amni_bml_t* b, uint32_t svc_id, uint32_t min_api, uint32_t max_api){
  if(b->n>=AMNI_BML_MAX || max_api<min_api) return 0u;
  b->s[b->n].svc_id=svc_id; b->s[b->n].min_api=min_api; b->s[b->n].max_api=max_api; ++b->n; return 1u;
}
uint32_t amni_bml_invoke(amni_bml_t* b, uint32_t svc_id, uint32_t client_api){
  for(uint32_t i=0u;i<b->n;++i){
    if(b->s[i].svc_id==svc_id){
      return (client_api>=b->s[i].min_api && client_api<=b->s[i].max_api) ? (++b->invoked, 1u) : (++b->rejected_api_incompat, 0u);
    }
  }
  ++b->rejected_api_incompat; return 0u;
}
