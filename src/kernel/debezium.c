#include "amni_core/debezium.h"
static amni_dbz_slot_t* amdbz_find(amni_dbz_t* d, uint32_t slot_id){ for(uint32_t i=0u;i<d->n_slots;++i) if(d->slots[i].slot_id==slot_id) return &d->slots[i]; return 0; }
void amni_dbz_init(amni_dbz_t* d){ d->n_slots=0u; d->committed=0u; d->rejected_offset_regress=0u; }
uint32_t amni_dbz_open(amni_dbz_t* d, uint32_t slot_id){
  if(d->n_slots>=AMNI_DBZ_MAX_SLOTS) return 0u;
  d->slots[d->n_slots].slot_id=slot_id; d->slots[d->n_slots].last_offset=0u; ++d->n_slots; return 1u;
}
uint32_t amni_dbz_commit(amni_dbz_t* d, uint32_t slot_id, uint32_t offset){
  amni_dbz_slot_t* s=amdbz_find(d,slot_id); if(!s) return 0u;
  if(offset<=s->last_offset){ ++d->rejected_offset_regress; return 0u; }
  s->last_offset=offset; ++d->committed; return 1u;
}
