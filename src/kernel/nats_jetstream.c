#include "amni_core/nats_jetstream.h"
static amni_njs_msg_t* amnjs_find(amni_njs_t* n, uint32_t seq){ for(uint32_t i=0u;i<n->n_msgs;++i) if(n->msgs[i].seq==seq) return &n->msgs[i]; return 0; }
void amni_njs_init(amni_njs_t* n){ n->n_msgs=0u; n->next_seq=1u; n->delivered=0u; n->rejected_ack_missing=0u; }
uint32_t amni_njs_publish(amni_njs_t* n){
  if(n->n_msgs>=AMNI_NJS_MAX_MSGS) return 0u;
  n->msgs[n->n_msgs].seq=n->next_seq; n->msgs[n->n_msgs].acked=0u; ++n->n_msgs; return n->next_seq++;
}
uint32_t amni_njs_ack(amni_njs_t* n, uint32_t seq){ amni_njs_msg_t* m=amnjs_find(n,seq); return m?(m->acked=1u,1u):0u; }
uint32_t amni_njs_deliver(amni_njs_t* n, uint32_t seq){
  amni_njs_msg_t* m=amnjs_find(n,seq); if(!m) return 0u;
  if(!m->acked){ ++n->rejected_ack_missing; return 0u; }
  ++n->delivered; return 1u;
}
