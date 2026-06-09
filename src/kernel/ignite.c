#include "amni_core/ignite.h"
void amni_ig_init(amni_ig_t* i){ i->n_parts=0u; i->affinity_hits=0u; i->rejected_affinity_miss=0u; }
uint32_t amni_ig_assign(amni_ig_t* i, uint32_t partition_id, uint32_t owner_node){
  if(i->n_parts>=AMNI_IG_MAX_PARTS) return 0u;
  i->parts[i->n_parts].partition_id=partition_id; i->parts[i->n_parts].owner_node=owner_node; ++i->n_parts; return 1u;
}
uint32_t amni_ig_access(amni_ig_t* i, uint32_t partition_id, uint32_t from_node){
  for(uint32_t j=0u;j<i->n_parts;++j) if(i->parts[j].partition_id==partition_id){
    if(i->parts[j].owner_node!=from_node){ ++i->rejected_affinity_miss; return 0u; }
    ++i->affinity_hits; return 1u;
  }
  ++i->rejected_affinity_miss; return 0u;
}
