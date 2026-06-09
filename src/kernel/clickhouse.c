#include "amni_core/clickhouse.h"
void amni_ch_init(amni_ch_t* c){ c->n_parts=0u; c->inserted=0u; c->rejected_part_bound_violation=0u; }
uint32_t amni_ch_create_part(amni_ch_t* c, uint32_t part_id, uint32_t min_key, uint32_t max_key){
  if(c->n_parts>=AMNI_CH_MAX_PARTS || min_key>max_key) return 0u;
  c->parts[c->n_parts].part_id=part_id; c->parts[c->n_parts].min_key=min_key; c->parts[c->n_parts].max_key=max_key; ++c->n_parts; return 1u;
}
uint32_t amni_ch_insert(amni_ch_t* c, uint32_t part_id, uint32_t key){
  for(uint32_t i=0u;i<c->n_parts;++i) if(c->parts[i].part_id==part_id){
    if(key<c->parts[i].min_key || key>c->parts[i].max_key){ ++c->rejected_part_bound_violation; return 0u; }
    ++c->inserted; return 1u;
  }
  ++c->rejected_part_bound_violation; return 0u;
}
