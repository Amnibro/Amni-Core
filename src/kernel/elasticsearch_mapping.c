#include "amni_core/elasticsearch_mapping.h"
void amni_esm_init(amni_esm_t* e){ e->n_fields=0u; e->indexed=0u; e->rejected_type_mismatch=0u; }
uint32_t amni_esm_map(amni_esm_t* e, uint32_t field_id, uint32_t type_tag){
  if(e->n_fields>=AMNI_ESM_MAX_FIELDS) return 0u;
  e->fields[e->n_fields].field_id=field_id; e->fields[e->n_fields].type_tag=type_tag; ++e->n_fields; return 1u;
}
uint32_t amni_esm_index(amni_esm_t* e, uint32_t field_id, uint32_t type_tag){
  for(uint32_t i=0u;i<e->n_fields;++i) if(e->fields[i].field_id==field_id){
    if(e->fields[i].type_tag!=type_tag){ ++e->rejected_type_mismatch; return 0u; }
    ++e->indexed; return 1u;
  }
  ++e->rejected_type_mismatch; return 0u;
}
