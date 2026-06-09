#include "amni_core/activemq.h"
void amni_amq_init(amni_amq_t* a){ a->n_subs=0u; a->delivered=0u; a->rejected_selector_mismatch=0u; }
uint32_t amni_amq_subscribe(amni_amq_t* a, uint32_t sub_id, uint32_t selector){
  if(a->n_subs>=AMNI_AMQ_MAX_SUBS) return 0u;
  a->subs[a->n_subs].sub_id=sub_id; a->subs[a->n_subs].selector=selector; ++a->n_subs; return 1u;
}
uint32_t amni_amq_send(amni_amq_t* a, uint32_t sub_id, uint32_t msg_tag){
  for(uint32_t i=0u;i<a->n_subs;++i) if(a->subs[i].sub_id==sub_id){
    if(a->subs[i].selector!=msg_tag){ ++a->rejected_selector_mismatch; return 0u; }
    ++a->delivered; return 1u;
  }
  ++a->rejected_selector_mismatch; return 0u;
}
