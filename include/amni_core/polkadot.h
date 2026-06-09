#ifndef AMNI_CORE_POLKADOT_H
#define AMNI_CORE_POLKADOT_H
#include <stdint.h>
#define AMNI_DOT_MAX_SLOTS 16u
#define AMNI_DOT_MAX_PARAS 32u
typedef struct { uint32_t para_id; uint32_t lease_end; } amni_dot_slot_t;
typedef struct { amni_dot_slot_t slots[AMNI_DOT_MAX_SLOTS]; uint32_t n_slots; uint32_t paras[AMNI_DOT_MAX_PARAS]; uint32_t n_paras; uint32_t blocks_ok; uint32_t rejected_no_slot; } amni_dot_t;
void amni_dot_init(amni_dot_t*);
uint32_t amni_dot_register_para(amni_dot_t*, uint32_t);
uint32_t amni_dot_lease_slot(amni_dot_t*, uint32_t, uint32_t);
uint32_t amni_dot_produce_block(amni_dot_t*, uint32_t);
#endif
