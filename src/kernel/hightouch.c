#include "amni_core/hightouch.h"
void amni_htc_init(amni_htc_t* h){ h->n=0u; h->activated=0u; h->rejected_dest_schema_drift=0u; }
uint32_t amni_htc_register(amni_htc_t* h, uint32_t dest_id, uint32_t schema_hash){
  if(h->n>=AMNI_HTC_MAX) return 0u;
  h->d[h->n].dest_id=dest_id; h->d[h->n].schema_hash=schema_hash; ++h->n; return 1u;
}
uint32_t amni_htc_activate(amni_htc_t* h, uint32_t dest_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<h->n;++i){
    if(h->d[i].dest_id==dest_id){
      return (h->d[i].schema_hash==observed_hash) ? (++h->activated, 1u) : (++h->rejected_dest_schema_drift, 0u);
    }
  }
  ++h->rejected_dest_schema_drift; return 0u;
}
