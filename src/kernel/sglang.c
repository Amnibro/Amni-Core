#include "amni_core/sglang.h"
static amni_sgl_prefix_t* amsgl_find(amni_sgl_t* s, uint32_t h){ for(uint32_t i=0u;i<s->n_prefixes;++i) if(s->prefixes[i].hash==h) return &s->prefixes[i]; return 0; }
void amni_sgl_init(amni_sgl_t* s){ s->n_prefixes=0u; s->hits_total=0u; s->inserts=0u; s->rejected_no_prefix=0u; }
uint32_t amni_sgl_insert(amni_sgl_t* s, uint32_t hash){
  if(amsgl_find(s,hash)) return 1u;
  if(s->n_prefixes>=AMNI_SGL_MAX_PREFIXES) return 0u;
  amni_sgl_prefix_t* p=&s->prefixes[s->n_prefixes++]; p->hash=hash; p->hits=0u; ++s->inserts; return 1u;
}
uint32_t amni_sgl_lookup(amni_sgl_t* s, uint32_t hash){
  amni_sgl_prefix_t* p=amsgl_find(s,hash);
  if(!p){ ++s->rejected_no_prefix; return 0u; }
  ++p->hits; ++s->hits_total; return 1u;
}
