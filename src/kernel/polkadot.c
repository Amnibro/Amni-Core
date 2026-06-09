#include "amni_core/polkadot.h"
static uint32_t amdot_para_known(amni_dot_t* d, uint32_t pid){ for(uint32_t i=0u;i<d->n_paras;++i) if(d->paras[i]==pid) return 1u; return 0u; }
void amni_dot_init(amni_dot_t* d){ d->n_slots=0u; d->n_paras=0u; d->blocks_ok=0u; d->rejected_no_slot=0u; }
uint32_t amni_dot_register_para(amni_dot_t* d, uint32_t pid){
  if(d->n_paras>=AMNI_DOT_MAX_PARAS) return 0u;
  d->paras[d->n_paras++]=pid; return 1u;
}
uint32_t amni_dot_lease_slot(amni_dot_t* d, uint32_t pid, uint32_t lease_end){
  if(!amdot_para_known(d,pid)) return 0u;
  if(d->n_slots>=AMNI_DOT_MAX_SLOTS) return 0u;
  amni_dot_slot_t* sl=&d->slots[d->n_slots++]; sl->para_id=pid; sl->lease_end=lease_end; return 1u;
}
uint32_t amni_dot_produce_block(amni_dot_t* d, uint32_t pid){
  for(uint32_t i=0u;i<d->n_slots;++i) if(d->slots[i].para_id==pid){ ++d->blocks_ok; return 1u; }
  ++d->rejected_no_slot; return 0u;
}
