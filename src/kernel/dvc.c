#include "amni_core/dvc.h"
static void amdv_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
static uint32_t amdv_has(amni_dvc_t* d, uint32_t h){ for(uint32_t i=0u;i<d->n_tracked;++i) if(d->tracked[i]==h) return 1u; return 0u; }
void amni_dvc_init(amni_dvc_t* d){ d->n_stages=0u; d->n_tracked=0u; d->stages_run=0u; d->rejected_dep_missing=0u; }
uint32_t amni_dvc_track(amni_dvc_t* d, uint32_t hash){
  if(d->n_tracked>=AMNI_DVC_MAX_TRACKED) return 0u;
  d->tracked[d->n_tracked++]=hash; return 1u;
}
uint32_t amni_dvc_add_stage(amni_dvc_t* d, const char* name){
  if(d->n_stages>=AMNI_DVC_MAX_STAGES) return 0u;
  amni_dvc_stage_t* s=&d->stages[d->n_stages++]; amdv_cp(s->name,name,64u); s->n_deps=0u; s->n_outs=0u; s->ran=0u; return 1u;
}
uint32_t amni_dvc_add_dep(amni_dvc_t* d, uint32_t stage, uint32_t hash){
  if(stage>=d->n_stages) return 0u; amni_dvc_stage_t* s=&d->stages[stage];
  if(s->n_deps>=AMNI_DVC_MAX_DEPS) return 0u;
  s->deps[s->n_deps++]=hash; return 1u;
}
uint32_t amni_dvc_add_out(amni_dvc_t* d, uint32_t stage, uint32_t hash){
  if(stage>=d->n_stages) return 0u; amni_dvc_stage_t* s=&d->stages[stage];
  if(s->n_outs>=AMNI_DVC_MAX_OUTS) return 0u;
  s->outs[s->n_outs++]=hash; return 1u;
}
uint32_t amni_dvc_run(amni_dvc_t* d, uint32_t stage){
  if(stage>=d->n_stages) return 0u; amni_dvc_stage_t* s=&d->stages[stage];
  for(uint32_t i=0u;i<s->n_deps;++i) if(!amdv_has(d,s->deps[i])){ ++d->rejected_dep_missing; return 0u; }
  for(uint32_t i=0u;i<s->n_outs;++i) amni_dvc_track(d,s->outs[i]);
  s->ran=1u; ++d->stages_run; return 1u;
}
