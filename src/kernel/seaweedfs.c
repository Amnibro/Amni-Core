#include "amni_core/seaweedfs.h"
void amni_swfs_init(amni_swfs_t* s){ s->n=0u; s->decoded=0u; s->rejected_erasure_lost=0u; }
uint32_t amni_swfs_add(amni_swfs_t* s, uint32_t vol_id, uint32_t shards_total, uint32_t shards_avail){
  if(s->n>=AMNI_SWFS_MAX) return 0u;
  s->v[s->n].vol_id=vol_id; s->v[s->n].shards_total=shards_total; s->v[s->n].shards_avail=shards_avail; ++s->n; return 1u;
}
uint32_t amni_swfs_read(amni_swfs_t* s, uint32_t vol_id, uint32_t min_required){
  for(uint32_t i=0u;i<s->n;++i){
    if(s->v[i].vol_id==vol_id){
      return (s->v[i].shards_avail>=min_required) ? (++s->decoded, 1u) : (++s->rejected_erasure_lost, 0u);
    }
  }
  ++s->rejected_erasure_lost; return 0u;
}
