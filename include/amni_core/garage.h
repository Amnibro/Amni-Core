#ifndef AMNI_CORE_GARAGE_H
#define AMNI_CORE_GARAGE_H
#include <stdint.h>
#define AMNI_GRG_MAX 16u
typedef struct { uint32_t zone_id; uint32_t rf; } amni_grg_zone_t;
typedef struct { amni_grg_zone_t z[AMNI_GRG_MAX]; uint32_t n; uint32_t replicated; uint32_t rejected_rf_unmet; } amni_grg_t;
void amni_grg_init(amni_grg_t* g);
uint32_t amni_grg_add(amni_grg_t* g, uint32_t zone_id, uint32_t rf);
uint32_t amni_grg_replicate(amni_grg_t* g, uint32_t zone_id, uint32_t actual_copies);
#endif
