#include "amni_core/ray_serve.h"
void amni_rsv_init(amni_rsv_t* r){ r->n=0u; r->routed=0u; r->rejected_replica_shortfall=0u; }
uint32_t amni_rsv_declare(amni_rsv_t* r, uint32_t dep_id, uint32_t target_replicas, uint32_t live_replicas){
  if(r->n>=AMNI_RSV_MAX) return 0u;
  r->d[r->n].dep_id=dep_id; r->d[r->n].target_replicas=target_replicas; r->d[r->n].live_replicas=live_replicas; ++r->n; return 1u;
}
uint32_t amni_rsv_route(amni_rsv_t* r, uint32_t dep_id){
  for(uint32_t i=0u;i<r->n;++i){
    if(r->d[i].dep_id==dep_id){
      return (r->d[i].live_replicas>=r->d[i].target_replicas) ? (++r->routed, 1u) : (++r->rejected_replica_shortfall, 0u);
    }
  }
  ++r->rejected_replica_shortfall; return 0u;
}
