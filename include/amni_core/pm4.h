#ifndef AMNI_CORE_PM4_H
#define AMNI_CORE_PM4_H
#include <stdint.h>
#define AMNI_PM4_RING_DWORDS 4096u
#define AMNI_PM4_TYPE_3 3u
#define AMNI_PM4_OP_NOP 0x10u
#define AMNI_PM4_OP_WRITE_DATA 0x37u
#define AMNI_PM4_OP_CLEAR_STATE 0x12u
#define AMNI_PM4_OP_DISPATCH_DIRECT 0x15u
#define AMNI_PM4_OP_DRAW_INDEX_AUTO 0x2Du
#define AMNI_PM4_OP_EVENT_WRITE 0x46u
#define AMNI_PM4_DISPATCH_INITIATOR 1u
typedef struct{
    uint32_t buf[AMNI_PM4_RING_DWORDS];
    uint32_t wptr;
    uint32_t rptr;
    uint32_t submitted;
}amni_pm4_ring_t;
void amni_pm4_ring_init(amni_pm4_ring_t* r);
uint32_t amni_pm4_header(uint32_t opcode, uint32_t count);
int amni_pm4_write_nop(amni_pm4_ring_t* r, uint32_t dwords);
int amni_pm4_write_clear(amni_pm4_ring_t* r, uint32_t rgba);
int amni_pm4_write_dispatch(amni_pm4_ring_t* r, uint32_t gx, uint32_t gy, uint32_t gz);
int amni_pm4_submit(amni_pm4_ring_t* r);
#endif
