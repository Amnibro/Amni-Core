#include "amni_core/lmdeploy.h"
void amni_lmd_init(amni_lmd_t* l, uint32_t n_slots){
  l->n_slots=(n_slots>AMNI_LMD_SLOTS)?AMNI_LMD_SLOTS:n_slots;
  for(uint32_t i=0u;i<AMNI_LMD_SLOTS;++i) l->busy[i]=0u;
  l->occupied=0u; l->scheduled=0u; l->rejected_no_slot=0u;
}
uint32_t amni_lmd_acquire(amni_lmd_t* l){
  for(uint32_t i=0u;i<l->n_slots;++i){
    if(!l->busy[i]){ l->busy[i]=1u; ++l->occupied; ++l->scheduled; return i+1u; }
  }
  ++l->rejected_no_slot; return 0u;
}
uint32_t amni_lmd_release(amni_lmd_t* l, uint32_t slot_idx){
  if(slot_idx==0u || slot_idx>l->n_slots) return 0u;
  uint32_t i=slot_idx-1u;
  return l->busy[i] ? (l->busy[i]=0u, --l->occupied, 1u) : 0u;
}
