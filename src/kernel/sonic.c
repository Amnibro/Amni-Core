#include "amni_core/sonic.h"
void amni_sn_init(amni_sn_t* s, uint32_t cap){ s->head=0u; s->tail=0u; s->cap=(cap>AMNI_SN_RING_CAP)?AMNI_SN_RING_CAP:cap; s->pushed=0u; s->rejected_ring_overflow=0u; }
uint32_t amni_sn_push(amni_sn_t* s, uint32_t v){
  uint32_t next=(s->tail+1u)%s->cap;
  if(next==s->head){ ++s->rejected_ring_overflow; return 0u; }
  s->ring[s->tail]=v; s->tail=next; ++s->pushed; return 1u;
}
uint32_t amni_sn_pop(amni_sn_t* s){
  if(s->head==s->tail) return 0u;
  uint32_t v=s->ring[s->head]; s->head=(s->head+1u)%s->cap; return v;
}
