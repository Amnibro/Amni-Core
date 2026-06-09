#include "amni_core/letta.h"
void amni_lta_init(amni_lta_t* l){ l->n=0u; l->recalled=0u; l->rejected_ttl_expired=0u; }
uint32_t amni_lta_store(amni_lta_t* l, uint32_t block_id, uint32_t now_ts, uint32_t ttl){
  if(l->n>=AMNI_LTA_MAX) return 0u;
  l->b[l->n].block_id=block_id; l->b[l->n].last_touch_ts=now_ts; l->b[l->n].ttl=ttl; ++l->n; return 1u;
}
uint32_t amni_lta_recall(amni_lta_t* l, uint32_t block_id, uint32_t now_ts){
  for(uint32_t i=0u;i<l->n;++i){
    if(l->b[i].block_id==block_id){
      return ((now_ts-l->b[i].last_touch_ts)<=l->b[i].ttl) ? (l->b[i].last_touch_ts=now_ts, ++l->recalled, 1u) : (++l->rejected_ttl_expired, 0u);
    }
  }
  ++l->rejected_ttl_expired; return 0u;
}
