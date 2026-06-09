#include "amni_core/dragonfly.h"
void amni_df_init(amni_df_t* d){ d->n_shards=0u; d->served=0u; d->rejected_wrong_thread=0u; }
uint32_t amni_df_assign(amni_df_t* d, uint32_t key, uint32_t owner_thread){
  if(d->n_shards>=AMNI_DF_MAX_SHARDS) return 0u;
  d->shards[d->n_shards].key=key; d->shards[d->n_shards].owner_thread=owner_thread; ++d->n_shards; return 1u;
}
uint32_t amni_df_access(amni_df_t* d, uint32_t key, uint32_t calling_thread){
  for(uint32_t i=0u;i<d->n_shards;++i) if(d->shards[i].key==key){
    if(d->shards[i].owner_thread!=calling_thread){ ++d->rejected_wrong_thread; return 0u; }
    ++d->served; return 1u;
  }
  return 0u;
}
