#ifndef AMNI_CORE_SEAWEEDFS_H
#define AMNI_CORE_SEAWEEDFS_H
#include <stdint.h>
#define AMNI_SWFS_MAX 16u
typedef struct { uint32_t vol_id; uint32_t shards_total; uint32_t shards_avail; } amni_swfs_vol_t;
typedef struct { amni_swfs_vol_t v[AMNI_SWFS_MAX]; uint32_t n; uint32_t decoded; uint32_t rejected_erasure_lost; } amni_swfs_t;
void amni_swfs_init(amni_swfs_t* s);
uint32_t amni_swfs_add(amni_swfs_t* s, uint32_t vol_id, uint32_t shards_total, uint32_t shards_avail);
uint32_t amni_swfs_read(amni_swfs_t* s, uint32_t vol_id, uint32_t min_required);
#endif
