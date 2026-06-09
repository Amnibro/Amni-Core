#ifndef AMNI_CORE_DRAGONFLY_H
#define AMNI_CORE_DRAGONFLY_H
#include <stdint.h>
#define AMNI_DF_MAX_SHARDS 16u
typedef struct { uint32_t key; uint32_t owner_thread; } amni_df_shard_t;
typedef struct { amni_df_shard_t shards[AMNI_DF_MAX_SHARDS]; uint32_t n_shards; uint32_t served; uint32_t rejected_wrong_thread; } amni_df_t;
void amni_df_init(amni_df_t*);
uint32_t amni_df_assign(amni_df_t*, uint32_t, uint32_t);
uint32_t amni_df_access(amni_df_t*, uint32_t, uint32_t);
#endif
