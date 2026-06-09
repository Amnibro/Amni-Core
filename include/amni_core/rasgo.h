#ifndef AMNI_CORE_RASGO_H
#define AMNI_CORE_RASGO_H
#include <stdint.h>
#define AMNI_RG_MAX 16u
typedef struct { uint32_t xform_id; uint32_t code_hash; } amni_rg_xform_t;
typedef struct { amni_rg_xform_t x[AMNI_RG_MAX]; uint32_t n; uint32_t applied; uint32_t rejected_xform_drift; } amni_rg_t;
void amni_rg_init(amni_rg_t* r);
uint32_t amni_rg_pin(amni_rg_t* r, uint32_t xform_id, uint32_t code_hash);
uint32_t amni_rg_apply(amni_rg_t* r, uint32_t xform_id, uint32_t observed_hash);
#endif
