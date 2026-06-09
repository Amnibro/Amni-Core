#ifndef AMNI_CORE_REBUFF_H
#define AMNI_CORE_REBUFF_H
#include <stdint.h>
typedef struct { uint32_t canary; uint32_t verified; uint32_t rejected_canary_mismatch; } amni_rbf_t;
void amni_rbf_init(amni_rbf_t* r, uint32_t canary);
uint32_t amni_rbf_check(amni_rbf_t* r, uint32_t observed_canary);
#endif
