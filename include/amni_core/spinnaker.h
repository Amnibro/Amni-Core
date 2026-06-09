#ifndef AMNI_CORE_SPINNAKER_H
#define AMNI_CORE_SPINNAKER_H
#include <stdint.h>
typedef struct { uint32_t stage_cap; uint32_t executed; uint32_t rejected_stage_cap; } amni_spg_t;
void amni_spg_init(amni_spg_t* s, uint32_t stage_cap);
uint32_t amni_spg_stage(amni_spg_t* s, uint32_t stage_count);
#endif
