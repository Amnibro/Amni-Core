#include "amni_core/airflow_scheduler.h"
static amni_afs_dag_t* amafs_find(amni_afs_t* a, uint32_t did){ for(uint32_t i=0u;i<a->n_dags;++i) if(a->dags[i].dag_id==did) return &a->dags[i]; return 0; }
void amni_afs_init(amni_afs_t* a){ a->n_dags=0u; a->now=0u; a->scheduled=0u; a->rejected_outside_schedule=0u; }
uint32_t amni_afs_register(amni_afs_t* a, uint32_t did, uint32_t start, uint32_t end){
  if(a->n_dags>=AMNI_AFS_MAX_DAGS) return 0u;
  a->dags[a->n_dags].dag_id=did; a->dags[a->n_dags].start=start; a->dags[a->n_dags].end=end; ++a->n_dags; return 1u;
}
uint32_t amni_afs_advance(amni_afs_t* a, uint32_t dt){ a->now+=dt; return 1u; }
uint32_t amni_afs_trigger(amni_afs_t* a, uint32_t did){
  amni_afs_dag_t* d=amafs_find(a,did); if(!d) return 0u;
  if(a->now<d->start || a->now>d->end){ ++a->rejected_outside_schedule; return 0u; }
  ++a->scheduled; return 1u;
}
