#ifndef AMNI_CORE_CLICKHOUSE_H
#define AMNI_CORE_CLICKHOUSE_H
#include <stdint.h>
#define AMNI_CH_MAX_PARTS 16u
typedef struct { uint32_t part_id; uint32_t min_key; uint32_t max_key; } amni_ch_part_t;
typedef struct { amni_ch_part_t parts[AMNI_CH_MAX_PARTS]; uint32_t n_parts; uint32_t inserted; uint32_t rejected_part_bound_violation; } amni_ch_t;
void amni_ch_init(amni_ch_t*);
uint32_t amni_ch_create_part(amni_ch_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_ch_insert(amni_ch_t*, uint32_t, uint32_t);
#endif
