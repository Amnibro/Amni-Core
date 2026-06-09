#include "amni_core/redpanda.h"
static amni_rp_part_t* amrp_find(amni_rp_t* r, uint32_t pid){ for(uint32_t i=0u;i<r->n_parts;++i) if(r->parts[i].partition_id==pid) return &r->parts[i]; return 0; }
void amni_rp_init(amni_rp_t* r){ r->n_parts=0u; r->produced=0u; r->rejected_leader_absent=0u; }
uint32_t amni_rp_create(amni_rp_t* r, uint32_t pid){
  if(r->n_parts>=AMNI_RP_MAX_PARTITIONS) return 0u;
  r->parts[r->n_parts].partition_id=pid; r->parts[r->n_parts].leader_node=0u; r->parts[r->n_parts].has_leader=0u; ++r->n_parts; return 1u;
}
uint32_t amni_rp_elect(amni_rp_t* r, uint32_t pid, uint32_t node){ amni_rp_part_t* p=amrp_find(r,pid); return p?(p->leader_node=node,p->has_leader=1u,1u):0u; }
uint32_t amni_rp_produce(amni_rp_t* r, uint32_t pid){
  amni_rp_part_t* p=amrp_find(r,pid); if(!p) return 0u;
  if(!p->has_leader){ ++r->rejected_leader_absent; return 0u; }
  ++r->produced; return 1u;
}
