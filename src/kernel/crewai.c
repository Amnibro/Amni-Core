#include "amni_core/crewai.h"
static amni_cr_role_t* amcr_find(amni_cr_crew_t* c, uint32_t rid){ for(uint32_t i=0u;i<c->n_roles;++i) if(c->roles[i].role_id==rid) return &c->roles[i]; return 0; }
void amni_cr_init(amni_cr_t* c){ c->n_crews=0u; c->executed=0u; c->rejected_role_unassigned=0u; }
uint32_t amni_cr_create_crew(amni_cr_t* c){
  if(c->n_crews>=AMNI_CR_MAX_CREWS) return 0u;
  amni_cr_crew_t* cr=&c->crews[c->n_crews++]; cr->n_roles=0u; cr->n_tasks=0u; return 1u;
}
uint32_t amni_cr_add_role(amni_cr_t* c, uint32_t cix, uint32_t role_id){
  if(cix>=c->n_crews) return 0u; amni_cr_crew_t* cr=&c->crews[cix];
  if(cr->n_roles>=AMNI_CR_MAX_ROLES) return 0u;
  amni_cr_role_t* r=&cr->roles[cr->n_roles++]; r->role_id=role_id; r->assigned_task=0u; return 1u;
}
uint32_t amni_cr_assign(amni_cr_t* c, uint32_t cix, uint32_t role_id, uint32_t task_id){
  if(cix>=c->n_crews) return 0u; amni_cr_role_t* r=amcr_find(&c->crews[cix],role_id);
  if(!r) return 0u; r->assigned_task=task_id; return 1u;
}
uint32_t amni_cr_execute(amni_cr_t* c, uint32_t cix, uint32_t role_id){
  if(cix>=c->n_crews){ ++c->rejected_role_unassigned; return 0u; }
  amni_cr_role_t* r=amcr_find(&c->crews[cix],role_id);
  if(!r||r->assigned_task==0u){ ++c->rejected_role_unassigned; return 0u; }
  ++c->executed; return 1u;
}
