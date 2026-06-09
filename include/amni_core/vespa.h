#ifndef AMNI_CORE_VESPA_H
#define AMNI_CORE_VESPA_H
#include <stdint.h>
#define AMNI_VSP_MAX 16u
typedef struct { uint32_t field_id; uint32_t rank; } amni_vsp_field_t;
typedef struct { amni_vsp_field_t f[AMNI_VSP_MAX]; uint32_t n; uint32_t scored; uint32_t rejected_rank_mismatch; } amni_vsp_t;
void amni_vsp_init(amni_vsp_t* v);
uint32_t amni_vsp_declare(amni_vsp_t* v, uint32_t field_id, uint32_t rank);
uint32_t amni_vsp_feed(amni_vsp_t* v, uint32_t field_id, uint32_t rank);
#endif
