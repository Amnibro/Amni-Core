#include "amni_core/triton.h"
void amni_tri_init(amni_tri_t* t){ t->n=0u; t->loaded=0u; t->rejected_vram_budget=0u; }
uint32_t amni_tri_register(amni_tri_t* t, uint32_t model_id, uint32_t vram_budget){
  if(t->n>=AMNI_TRI_MAX) return 0u;
  t->m[t->n].model_id=model_id; t->m[t->n].vram_budget=vram_budget; t->m[t->n].vram_used=0u; ++t->n; return 1u;
}
uint32_t amni_tri_load(amni_tri_t* t, uint32_t model_id, uint32_t need_bytes){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->m[i].model_id==model_id){
      if(t->m[i].vram_used+need_bytes>t->m[i].vram_budget){ ++t->rejected_vram_budget; return 0u; }
      t->m[i].vram_used+=need_bytes; ++t->loaded; return 1u;
    }
  }
  ++t->rejected_vram_budget; return 0u;
}
