#include "amni_core/loki.h"
static amni_loki_stream_t* amloki_find(amni_loki_t* l, uint32_t label){ for(uint32_t i=0u;i<l->n_streams;++i) if(l->streams[i].label==label) return &l->streams[i]; return 0; }
void amni_loki_init(amni_loki_t* l){ l->n_streams=0u; l->pushed=0u; l->rejected_label_unknown=0u; }
uint32_t amni_loki_register_label(amni_loki_t* l, uint32_t label){
  if(l->n_streams>=AMNI_LOKI_MAX_LABELS) return 0u;
  amni_loki_stream_t* s=&l->streams[l->n_streams++]; s->label=label; s->n_entries=0u; return 1u;
}
uint32_t amni_loki_push(amni_loki_t* l, uint32_t label){
  amni_loki_stream_t* s=amloki_find(l,label);
  if(!s){ ++l->rejected_label_unknown; return 0u; }
  if(s->n_entries>=AMNI_LOKI_MAX_ENTRIES) return 0u;
  ++s->n_entries; ++l->pushed; return 1u;
}
