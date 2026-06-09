#include "amni_core/prefect.h"
static amni_prefect_run_t* ampfc_find(amni_prefect_t* p, uint32_t rid){ for(uint32_t i=0u;i<p->n_runs;++i) if(p->runs[i].run_id==rid) return &p->runs[i]; return 0; }
static uint32_t ampfc_legal(uint32_t from, uint32_t to){
  return (from==AMNI_PREFECT_PENDING && to==AMNI_PREFECT_RUNNING) || (from==AMNI_PREFECT_RUNNING && (to==AMNI_PREFECT_COMPLETED || to==AMNI_PREFECT_FAILED));
}
void amni_prefect_init(amni_prefect_t* p){ p->n_runs=0u; p->transitions=0u; p->rejected_invalid_transition=0u; }
uint32_t amni_prefect_create(amni_prefect_t* p, uint32_t rid){
  if(p->n_runs>=AMNI_PREFECT_MAX_RUNS) return 0u;
  p->runs[p->n_runs].run_id=rid; p->runs[p->n_runs].state=AMNI_PREFECT_PENDING; ++p->n_runs; return 1u;
}
uint32_t amni_prefect_transition(amni_prefect_t* p, uint32_t rid, uint32_t to){
  amni_prefect_run_t* r=ampfc_find(p,rid); if(!r) return 0u;
  if(!ampfc_legal(r->state,to)){ ++p->rejected_invalid_transition; return 0u; }
  r->state=to; ++p->transitions; return 1u;
}
