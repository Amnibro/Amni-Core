#include "amni_core/triton_serve.h"
static void amtrt_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
static uint32_t amtrt_has_backend(amni_trt_t* t, uint32_t bid){ for(uint32_t i=0u;i<t->n_backends;++i) if(t->backends[i]==bid) return 1u; return 0u; }
void amni_trt_init(amni_trt_t* t){ t->n_models=0u; t->n_backends=0u; t->infers=0u; t->rejected_no_backend=0u; }
uint32_t amni_trt_register_backend(amni_trt_t* t, uint32_t bid){
  if(t->n_backends>=AMNI_TRT_MAX_BACKENDS) return 0u;
  t->backends[t->n_backends++]=bid; return 1u;
}
uint32_t amni_trt_register_model(amni_trt_t* t, const char* name, uint32_t bid){
  if(!amtrt_has_backend(t,bid)){ ++t->rejected_no_backend; return 0u; }
  if(t->n_models>=AMNI_TRT_MAX_MODELS) return 0u;
  amni_trt_model_t* m=&t->models[t->n_models++]; amtrt_cp(m->name,name,32u); m->backend_id=bid; return 1u;
}
uint32_t amni_trt_infer(amni_trt_t* t, uint32_t mix){
  if(mix>=t->n_models) return 0u;
  if(!amtrt_has_backend(t,t->models[mix].backend_id)){ ++t->rejected_no_backend; return 0u; }
  ++t->infers; return 1u;
}
