#ifndef AMNI_CORE_M3_H
#define AMNI_CORE_M3_H
#include <stdint.h>
#define AMNI_M3_MAX 16u
typedef struct { uint32_t shard_id; uint32_t rollup_resolution; uint32_t points; } amni_m3_shard_t;
typedef struct { amni_m3_shard_t s[AMNI_M3_MAX]; uint32_t n; uint32_t rolled; uint32_t rejected_resolution_mismatch; } amni_m3_t;
void amni_m3_init(amni_m3_t* m);
uint32_t amni_m3_add(amni_m3_t* m, uint32_t shard_id, uint32_t rollup_resolution);
uint32_t amni_m3_rollup(amni_m3_t* m, uint32_t shard_id, uint32_t resolution);
#endif
