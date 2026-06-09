#include "amni_core/autogen.h"
static amni_ag_agent_t* amag_find(amni_ag_t* a, uint32_t id){ for(uint32_t i=0u;i<a->n_agents;++i) if(a->agents[i].id==id) return &a->agents[i]; return 0; }
void amni_ag_init(amni_ag_t* a){ a->n_agents=0u; a->routed=0u; a->rejected_unknown_recipient=0u; }
uint32_t amni_ag_register(amni_ag_t* a, uint32_t id){
  if(a->n_agents>=AMNI_AG_MAX_AGENTS) return 0u;
  amni_ag_agent_t* ag=&a->agents[a->n_agents++]; ag->id=id; ag->inbox=0u; return 1u;
}
uint32_t amni_ag_send(amni_ag_t* a, uint32_t from, uint32_t to){
  if(!amag_find(a,from)){ ++a->rejected_unknown_recipient; return 0u; }
  amni_ag_agent_t* dst=amag_find(a,to);
  if(!dst){ ++a->rejected_unknown_recipient; return 0u; }
  if(dst->inbox>=AMNI_AG_MAX_MSGS) return 0u;
  ++dst->inbox; ++a->routed; return 1u;
}
