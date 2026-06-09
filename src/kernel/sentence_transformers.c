#include "amni_core/sentence_transformers.h"
static void amst_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_st_init(amni_st_t* s){ s->n_models=0u; s->n_cache=0u; s->encodes=0u; s->rejected_model_unknown=0u; }
uint32_t amni_st_register(amni_st_t* s, const char* name, uint32_t dim){
  if(s->n_models>=AMNI_ST_MAX_MODELS) return 0u;
  amni_st_model_t* m=&s->models[s->n_models++]; amst_cp(m->name,name,32u); m->dim=dim; return 1u;
}
uint32_t amni_st_encode(amni_st_t* s, uint32_t mix, uint32_t text_hash){
  if(mix>=s->n_models){ ++s->rejected_model_unknown; return 0u; }
  if(s->n_cache<AMNI_ST_MAX_CACHE){ s->cache[s->n_cache].hash=text_hash; s->cache[s->n_cache].mix=mix; ++s->n_cache; }
  ++s->encodes; return 1u;
}
