#ifndef AMNI_CORE_LMDEPLOY_H
#define AMNI_CORE_LMDEPLOY_H
#include <stdint.h>
#define AMNI_LMD_SLOTS 16u
typedef struct { uint32_t busy[AMNI_LMD_SLOTS]; uint32_t n_slots; uint32_t occupied; uint32_t scheduled; uint32_t rejected_no_slot; } amni_lmd_t;
void amni_lmd_init(amni_lmd_t* l, uint32_t n_slots);
uint32_t amni_lmd_acquire(amni_lmd_t* l);
uint32_t amni_lmd_release(amni_lmd_t* l, uint32_t slot_idx);
#endif
