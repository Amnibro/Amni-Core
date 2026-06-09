#include "amni_core/cockroach.h"
static amni_crdb_range_t* amcrdb_find(amni_crdb_t* c, uint32_t rid){ for(uint32_t i=0u;i<c->n_ranges;++i) if(c->ranges[i].range_id==rid) return &c->ranges[i]; return 0; }
void amni_crdb_init(amni_crdb_t* c){ c->n_ranges=0u; c->writes=0u; c->rejected_leader_absent=0u; }
uint32_t amni_crdb_create_range(amni_crdb_t* c, uint32_t rid){
  if(c->n_ranges>=AMNI_CRDB_MAX_RANGES) return 0u;
  c->ranges[c->n_ranges].range_id=rid; c->ranges[c->n_ranges].leader_node=0u; c->ranges[c->n_ranges].has_leader=0u; ++c->n_ranges; return 1u;
}
uint32_t amni_crdb_elect(amni_crdb_t* c, uint32_t rid, uint32_t node){ amni_crdb_range_t* r=amcrdb_find(c,rid); return r?(r->leader_node=node,r->has_leader=1u,1u):0u; }
uint32_t amni_crdb_write(amni_crdb_t* c, uint32_t rid){
  amni_crdb_range_t* r=amcrdb_find(c,rid); if(!r) return 0u;
  if(!r->has_leader){ ++c->rejected_leader_absent; return 0u; }
  ++c->writes; return 1u;
}
