#ifndef AMNI_CORE_SWAP_H
#define AMNI_CORE_SWAP_H
#include <stdint.h>
#define AMNI_SWAP_SLOTS_MAX 64u
#define AMNI_SWAP_PAGE_BYTES 4096u
#define AMNI_SWAP_PRESSURE_LOW 0u
#define AMNI_SWAP_PRESSURE_MED 1u
#define AMNI_SWAP_PRESSURE_HIGH 2u
typedef struct{
    uint32_t in_use;
    uint32_t pinned;
    uint32_t owner_pid;
    uint64_t page_id;
    uint8_t data[AMNI_SWAP_PAGE_BYTES];
}amni_swap_slot_t;
typedef struct{
    amni_swap_slot_t slots[AMNI_SWAP_SLOTS_MAX];
    uint32_t used;
    uint64_t swap_outs;
    uint64_t swap_ins;
    uint64_t rejected_pinned;
    uint64_t rejected_full;
    uint32_t pressure;
}amni_swap_ctx_t;
void amni_swap_init(amni_swap_ctx_t* ctx);
int amni_swap_out(amni_swap_ctx_t* ctx, uint32_t pid, uint64_t page_id, const uint8_t* page, uint32_t pinned);
int amni_swap_in(amni_swap_ctx_t* ctx, uint64_t page_id, uint8_t* out);
int amni_swap_free(amni_swap_ctx_t* ctx, uint64_t page_id);
uint32_t amni_swap_pressure(const amni_swap_ctx_t* ctx);
uint32_t amni_swap_used(const amni_swap_ctx_t* ctx);
#endif
