#include "amni_core/kubeflow.h"
static void amkf_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_kubeflow_init(amni_kubeflow_t* k){ k->n_pipes=0u; k->comps_run=0u; k->rejected_parent_unfinished=0u; }
uint32_t amni_kubeflow_create_pipe(amni_kubeflow_t* k, const char* name){
  if(k->n_pipes>=AMNI_KUBEFLOW_MAX_PIPES) return 0u;
  amni_kubeflow_pipe_t* p=&k->pipes[k->n_pipes++]; amkf_cp(p->name,name,64u); p->n_comps=0u; return 1u;
}
uint32_t amni_kubeflow_add_comp(amni_kubeflow_t* k, uint32_t pipe, const char* name, int parent){
  if(pipe>=k->n_pipes) return 0u; amni_kubeflow_pipe_t* p=&k->pipes[pipe];
  if(p->n_comps>=AMNI_KUBEFLOW_MAX_COMPS) return 0u;
  amni_kubeflow_comp_t* c=&p->comps[p->n_comps++]; amkf_cp(c->name,name,64u); c->parent=parent; c->done=0u; return 1u;
}
uint32_t amni_kubeflow_run_comp(amni_kubeflow_t* k, uint32_t pipe, uint32_t cix){
  if(pipe>=k->n_pipes) return 0u; amni_kubeflow_pipe_t* p=&k->pipes[pipe];
  if(cix>=p->n_comps) return 0u; amni_kubeflow_comp_t* c=&p->comps[cix];
  if(c->parent>=0 && !p->comps[c->parent].done){ ++k->rejected_parent_unfinished; return 0u; }
  c->done=1u; ++k->comps_run; return 1u;
}
