#include "amni_core/solr.h"
void amni_sr_init(amni_sr_t* s){ s->n_fields=0u; s->indexed=0u; s->rejected_field_type=0u; }
uint32_t amni_sr_declare(amni_sr_t* s, uint32_t field_id, uint32_t type){
  if(s->n_fields>=AMNI_SR_MAX_FIELDS) return 0u;
  s->fields[s->n_fields].field_id=field_id; s->fields[s->n_fields].type=type; ++s->n_fields; return 1u;
}
uint32_t amni_sr_index(amni_sr_t* s, uint32_t field_id, uint32_t value_type){
  for(uint32_t i=0u;i<s->n_fields;++i) if(s->fields[i].field_id==field_id){
    if(s->fields[i].type!=value_type){ ++s->rejected_field_type; return 0u; }
    ++s->indexed; return 1u;
  }
  ++s->rejected_field_type; return 0u;
}
