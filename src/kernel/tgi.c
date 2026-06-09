#include "amni_core/tgi.h"
void amni_tgi_init(amni_tgi_t* t){ t->head=0u; t->tail=0u; t->depth=0u; t->served=0u; t->rejected_queue_full=0u; }
uint32_t amni_tgi_enqueue(amni_tgi_t* t, uint32_t rid){
  if(t->depth>=AMNI_TGI_MAX_QUEUE){ ++t->rejected_queue_full; return 0u; }
  t->queue[t->tail].req_id=rid; t->queue[t->tail].status=1u;
  t->tail=(t->tail+1u)%AMNI_TGI_MAX_QUEUE; ++t->depth; return 1u;
}
uint32_t amni_tgi_serve(amni_tgi_t* t){
  if(t->depth==0u) return 0u;
  t->head=(t->head+1u)%AMNI_TGI_MAX_QUEUE; --t->depth; ++t->served; return 1u;
}
