#include "amni_core/solana.h"
void amni_sol_init(amni_sol_t* s){ s->n_slots=0u; s->n_leaders=0u; s->produced=0u; s->rejected_not_leader=0u; }
uint32_t amni_sol_register_leader(amni_sol_t* s, uint32_t id){
  if(s->n_leaders>=AMNI_SOL_MAX_LEADERS) return 0u;
  s->leaders[s->n_leaders++]=id; return 1u;
}
uint32_t amni_sol_assign_slot(amni_sol_t* s, uint32_t slot, uint32_t leader){
  if(s->n_slots>=AMNI_SOL_MAX_SLOTS) return 0u;
  amni_sol_slot_t* sl=&s->slots[s->n_slots++]; sl->slot=slot; sl->leader=leader; return 1u;
}
uint32_t amni_sol_produce(amni_sol_t* s, uint32_t slot, uint32_t producer){
  for(uint32_t i=0u;i<s->n_slots;++i){
    if(s->slots[i].slot==slot){
      if(s->slots[i].leader!=producer){ ++s->rejected_not_leader; return 0u; }
      ++s->produced; return 1u;
    }
  }
  return 0u;
}
