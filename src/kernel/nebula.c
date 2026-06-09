#include "amni_core/nebula.h"
void amni_neb_init(amni_neb_t* n){ n->n=0u; n->committed=0u; n->rejected_quorum_lost=0u; }
uint32_t amni_neb_add(amni_neb_t* n, uint32_t part_id, uint32_t replicas_total, uint32_t replicas_alive, uint32_t quorum){
  if(n->n>=AMNI_NEB_MAX || replicas_alive>replicas_total) return 0u;
  n->p[n->n].part_id=part_id; n->p[n->n].replicas_total=replicas_total;
  n->p[n->n].replicas_alive=replicas_alive; n->p[n->n].quorum=quorum; ++n->n; return 1u;
}
uint32_t amni_neb_commit(amni_neb_t* n, uint32_t part_id){
  for(uint32_t i=0u;i<n->n;++i){
    if(n->p[i].part_id==part_id){
      return (n->p[i].replicas_alive>=n->p[i].quorum) ? (++n->committed, 1u) : (++n->rejected_quorum_lost, 0u);
    }
  }
  ++n->rejected_quorum_lost; return 0u;
}
