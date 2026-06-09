#include "amni_core/wandb.h"
static void amwb_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_wandb_init(amni_wandb_t* w){ w->n_projs=0u; w->logs_total=0u; w->rejected_not_running=0u; }
uint32_t amni_wandb_create_proj(amni_wandb_t* w, const char* name){
  if(w->n_projs>=AMNI_WANDB_MAX_PROJS) return 0u;
  amni_wandb_proj_t* p=&w->projs[w->n_projs++]; amwb_cp(p->name,name,64u); p->n_runs=0u; return 1u;
}
uint32_t amni_wandb_start_run(amni_wandb_t* w, uint32_t proj){
  if(proj>=w->n_projs) return 0u; amni_wandb_proj_t* p=&w->projs[proj];
  if(p->n_runs>=AMNI_WANDB_MAX_RUNS) return 0u;
  amni_wandb_run_t* r=&p->runs[p->n_runs++]; r->status=AMNI_WANDB_RUNNING; r->n_logs=0u; return 1u;
}
uint32_t amni_wandb_log(amni_wandb_t* w, uint32_t proj, uint32_t run){
  if(proj>=w->n_projs) return 0u; amni_wandb_proj_t* p=&w->projs[proj];
  if(run>=p->n_runs) return 0u; amni_wandb_run_t* r=&p->runs[run];
  if(r->status!=AMNI_WANDB_RUNNING){ ++w->rejected_not_running; return 0u; }
  ++r->n_logs; ++w->logs_total; return 1u;
}
uint32_t amni_wandb_finish(amni_wandb_t* w, uint32_t proj, uint32_t run){
  if(proj>=w->n_projs) return 0u; amni_wandb_proj_t* p=&w->projs[proj];
  if(run>=p->n_runs) return 0u; amni_wandb_run_t* r=&p->runs[run];
  if(r->status!=AMNI_WANDB_RUNNING) return 0u; r->status=AMNI_WANDB_FINISHED; return 1u;
}
