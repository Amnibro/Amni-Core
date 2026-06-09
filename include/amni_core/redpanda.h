#ifndef AMNI_CORE_REDPANDA_H
#define AMNI_CORE_REDPANDA_H
#include <stdint.h>
#define AMNI_RP_MAX_PARTITIONS 16u
typedef struct { uint32_t partition_id; uint32_t leader_node; uint32_t has_leader; } amni_rp_part_t;
typedef struct { amni_rp_part_t parts[AMNI_RP_MAX_PARTITIONS]; uint32_t n_parts; uint32_t produced; uint32_t rejected_leader_absent; } amni_rp_t;
void amni_rp_init(amni_rp_t*);
uint32_t amni_rp_create(amni_rp_t*, uint32_t);
uint32_t amni_rp_elect(amni_rp_t*, uint32_t, uint32_t);
uint32_t amni_rp_produce(amni_rp_t*, uint32_t);
#endif
