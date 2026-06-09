#ifndef AMNI_CORE_IGNITE_H
#define AMNI_CORE_IGNITE_H
#include <stdint.h>
#define AMNI_IG_MAX_PARTS 16u
typedef struct { uint32_t partition_id; uint32_t owner_node; } amni_ig_part_t;
typedef struct { amni_ig_part_t parts[AMNI_IG_MAX_PARTS]; uint32_t n_parts; uint32_t affinity_hits; uint32_t rejected_affinity_miss; } amni_ig_t;
void amni_ig_init(amni_ig_t*);
uint32_t amni_ig_assign(amni_ig_t*, uint32_t, uint32_t);
uint32_t amni_ig_access(amni_ig_t*, uint32_t, uint32_t);
#endif
