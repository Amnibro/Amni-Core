#ifndef AMNI_CORE_SDMA_H
#define AMNI_CORE_SDMA_H
#include <stdint.h>
#define AMNI_SDMA_RING_DWORDS 2048u
#define AMNI_SDMA_OP_NOP 0x00u
#define AMNI_SDMA_OP_COPY 0x01u
#define AMNI_SDMA_SUB_COPY_LINEAR 0x00u
typedef struct{
    uint32_t buf[AMNI_SDMA_RING_DWORDS];
    uint32_t wptr;
    uint32_t rptr;
    uint32_t submitted;
}amni_sdma_ring_t;
void amni_sdma_ring_init(amni_sdma_ring_t* r);
uint32_t amni_sdma_header(uint32_t opcode, uint32_t sub_op);
int amni_sdma_copy_linear(amni_sdma_ring_t* r, uint64_t src, uint64_t dst, uint32_t bytes);
int amni_sdma_submit(amni_sdma_ring_t* r);
#endif
