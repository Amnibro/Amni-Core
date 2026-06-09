#include "amni_core/ollama.h"
static void amol_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_ollama_init(amni_ollama_t* o){ o->n_models=0u; o->generations=0u; o->rejected_model_not_loaded=0u; }
uint32_t amni_ollama_pull(amni_ollama_t* o, const char* name){
  if(o->n_models>=AMNI_OLLAMA_MAX_MODELS) return 0u;
  amni_ollama_model_t* m=&o->models[o->n_models++]; amol_cp(m->name,name,32u); m->loaded=0u; return 1u;
}
uint32_t amni_ollama_load(amni_ollama_t* o, uint32_t ix){
  if(ix>=o->n_models) return 0u; o->models[ix].loaded=1u; return 1u;
}
uint32_t amni_ollama_generate(amni_ollama_t* o, uint32_t ix){
  if(ix>=o->n_models){ ++o->rejected_model_not_loaded; return 0u; }
  if(!o->models[ix].loaded){ ++o->rejected_model_not_loaded; return 0u; }
  ++o->generations; return 1u;
}
