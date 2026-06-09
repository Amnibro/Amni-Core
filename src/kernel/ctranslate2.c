#include "amni_core/ctranslate2.h"
void amni_ct2_init(amni_ct2_t* c){ c->n=0u; c->translated=0u; c->rejected_device_unavailable=0u; }
uint32_t amni_ct2_load(amni_ct2_t* c, uint32_t model_id, uint32_t device){
  if(c->n>=AMNI_CT2_MAX || (device!=AMNI_CT2_DEV_CPU && device!=AMNI_CT2_DEV_CUDA)) return 0u;
  c->m[c->n].model_id=model_id; c->m[c->n].device=device; ++c->n; return 1u;
}
uint32_t amni_ct2_translate(amni_ct2_t* c, uint32_t model_id, uint32_t request_device){
  for(uint32_t i=0u;i<c->n;++i){
    if(c->m[i].model_id==model_id){
      return (c->m[i].device==request_device) ? (++c->translated, 1u) : (++c->rejected_device_unavailable, 0u);
    }
  }
  ++c->rejected_device_unavailable; return 0u;
}
