#include "amni_core/airflow.h"
static void amaf_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_airflow_init(amni_airflow_t* a){ a->n_dags=0u; a->tasks_run=0u; a->rejected_dep_unmet=0u; }
uint32_t amni_airflow_add_dag(amni_airflow_t* a, const char* name){
  if(a->n_dags>=AMNI_AIRFLOW_MAX_DAGS) return 0u;
  amni_airflow_dag_t* d=&a->dags[a->n_dags++]; amaf_cp(d->name,name,64u); d->n_tasks=0u; return 1u;
}
uint32_t amni_airflow_add_task(amni_airflow_t* a, uint32_t dag, const char* id, int parent){
  if(dag>=a->n_dags) return 0u; amni_airflow_dag_t* d=&a->dags[dag];
  if(d->n_tasks>=AMNI_AIRFLOW_MAX_TASKS) return 0u;
  amni_airflow_task_t* t=&d->tasks[d->n_tasks++]; amaf_cp(t->id,id,64u); t->parent=parent; t->done=0u; return 1u;
}
uint32_t amni_airflow_run_task(amni_airflow_t* a, uint32_t dag, uint32_t tix){
  if(dag>=a->n_dags) return 0u; amni_airflow_dag_t* d=&a->dags[dag];
  if(tix>=d->n_tasks) return 0u; amni_airflow_task_t* t=&d->tasks[tix];
  if(t->parent>=0 && !d->tasks[t->parent].done){ ++a->rejected_dep_unmet; return 0u; }
  t->done=1u; ++a->tasks_run; return 1u;
}
