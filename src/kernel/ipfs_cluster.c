#include "amni_core/ipfs_cluster.h"
void amni_ipfsc_init(amni_ipfsc_t* c){ c->n_pins=0u; c->healthy=0u; c->rejected_underreplicated=0u; }
uint32_t amni_ipfsc_pin(amni_ipfsc_t* c, uint32_t cid, uint32_t replicas){
  if(c->n_pins>=AMNI_IPFSC_MAX_PINS) return 0u;
  if(replicas<AMNI_IPFSC_MIN_REPLICAS){ ++c->rejected_underreplicated; return 0u; }
  amni_ipfsc_pin_t* p=&c->pins[c->n_pins++]; p->cid=cid; p->replicas=replicas; return 1u;
}
uint32_t amni_ipfsc_health_check(amni_ipfsc_t* c){
  c->healthy=0u;
  for(uint32_t i=0u;i<c->n_pins;++i) if(c->pins[i].replicas>=AMNI_IPFSC_MIN_REPLICAS) ++c->healthy;
  return c->healthy;
}
