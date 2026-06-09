#include "amni_core/mlflow.h"
static void amml_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_mlflow_init(amni_mlflow_t* m){ m->n_exps=0u; m->metrics_logged=0u; m->rejected_not_active=0u; }
uint32_t amni_mlflow_create_exp(amni_mlflow_t* m, const char* name){
  if(m->n_exps>=AMNI_MLFLOW_MAX_EXPS) return 0u;
  amni_mlflow_exp_t* e=&m->exps[m->n_exps++]; amml_cp(e->name,name,64u); e->n_runs=0u; return 1u;
}
uint32_t amni_mlflow_start_run(amni_mlflow_t* m, uint32_t exp){
  if(exp>=m->n_exps) return 0u; amni_mlflow_exp_t* e=&m->exps[exp];
  if(e->n_runs>=AMNI_MLFLOW_MAX_RUNS) return 0u;
  amni_mlflow_run_t* r=&e->runs[e->n_runs++]; r->status=AMNI_MLFLOW_ACTIVE; r->n_metrics=0u; return 1u;
}
uint32_t amni_mlflow_log_metric(amni_mlflow_t* m, uint32_t exp, uint32_t run){
  if(exp>=m->n_exps) return 0u; amni_mlflow_exp_t* e=&m->exps[exp];
  if(run>=e->n_runs) return 0u; amni_mlflow_run_t* r=&e->runs[run];
  if(r->status!=AMNI_MLFLOW_ACTIVE){ ++m->rejected_not_active; return 0u; }
  ++r->n_metrics; ++m->metrics_logged; return 1u;
}
uint32_t amni_mlflow_finish_run(amni_mlflow_t* m, uint32_t exp, uint32_t run, uint32_t ok){
  if(exp>=m->n_exps) return 0u; amni_mlflow_exp_t* e=&m->exps[exp];
  if(run>=e->n_runs) return 0u; amni_mlflow_run_t* r=&e->runs[run];
  if(r->status!=AMNI_MLFLOW_ACTIVE) return 0u;
  r->status=ok?AMNI_MLFLOW_FINISHED:AMNI_MLFLOW_FAILED; return 1u;
}
