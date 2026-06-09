#include "amni_core/cadence.h"
static amni_cadence_dec_t* amcad_find(amni_cadence_t* c, uint32_t did){ for(uint32_t i=0u;i<c->n_decs;++i) if(c->decs[i].decision_id==did) return &c->decs[i]; return 0; }
void amni_cadence_init(amni_cadence_t* c){ c->n_decs=0u; c->now=0u; c->completed=0u; c->rejected_decision_timeout=0u; }
uint32_t amni_cadence_issue(amni_cadence_t* c, uint32_t did, uint32_t deadline){
  if(c->n_decs>=AMNI_CADENCE_MAX_DECISIONS) return 0u;
  c->decs[c->n_decs].decision_id=did; c->decs[c->n_decs].deadline=c->now+deadline; ++c->n_decs; return 1u;
}
uint32_t amni_cadence_advance(amni_cadence_t* c, uint32_t dt){ c->now+=dt; return 1u; }
uint32_t amni_cadence_complete(amni_cadence_t* c, uint32_t did){
  amni_cadence_dec_t* d=amcad_find(c,did); if(!d) return 0u;
  if(c->now>d->deadline){ ++c->rejected_decision_timeout; return 0u; }
  ++c->completed; return 1u;
}
