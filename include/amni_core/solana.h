#ifndef AMNI_CORE_SOLANA_H
#define AMNI_CORE_SOLANA_H
#include <stdint.h>
#define AMNI_SOL_MAX_SLOTS 32u
#define AMNI_SOL_MAX_LEADERS 16u
typedef struct { uint32_t slot; uint32_t leader; } amni_sol_slot_t;
typedef struct { amni_sol_slot_t slots[AMNI_SOL_MAX_SLOTS]; uint32_t n_slots; uint32_t leaders[AMNI_SOL_MAX_LEADERS]; uint32_t n_leaders; uint32_t produced; uint32_t rejected_not_leader; } amni_sol_t;
void amni_sol_init(amni_sol_t*);
uint32_t amni_sol_register_leader(amni_sol_t*, uint32_t);
uint32_t amni_sol_assign_slot(amni_sol_t*, uint32_t, uint32_t);
uint32_t amni_sol_produce(amni_sol_t*, uint32_t, uint32_t);
#endif
