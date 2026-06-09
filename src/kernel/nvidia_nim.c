#include "amni_core/nvidia_nim.h"
void amni_nim_init(amni_nim_t* n){ n->n=0u; n->served=0u; n->rejected_not_allowlisted=0u; }
uint32_t amni_nim_register(amni_nim_t* n, uint32_t model_id, uint32_t allowlisted){
  if(n->n>=AMNI_NIM_MAX) return 0u;
  n->m[n->n].model_id=model_id; n->m[n->n].allowlisted=allowlisted?1u:0u; ++n->n; return 1u;
}
uint32_t amni_nim_serve(amni_nim_t* n, uint32_t model_id){
  for(uint32_t i=0u;i<n->n;++i){
    if(n->m[i].model_id==model_id){
      return n->m[i].allowlisted ? (++n->served, 1u) : (++n->rejected_not_allowlisted, 0u);
    }
  }
  ++n->rejected_not_allowlisted; return 0u;
}
