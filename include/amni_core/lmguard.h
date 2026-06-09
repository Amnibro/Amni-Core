#ifndef AMNI_CORE_LMGUARD_H
#define AMNI_CORE_LMGUARD_H
#include <stdint.h>
typedef struct { uint32_t n_scanners; uint32_t next_expected; uint32_t advanced; uint32_t rejected_chain_out_of_order; } amni_lmg_t;
void amni_lmg_init(amni_lmg_t* l, uint32_t n_scanners);
uint32_t amni_lmg_step(amni_lmg_t* l, uint32_t scanner_idx);
uint32_t amni_lmg_complete(amni_lmg_t* l);
#endif
