#include "amni_core/sdma.h"
void amni_sdma_ring_init(amni_sdma_ring_t* r){
    if(!r)return;
    for(uint32_t i=0;i<AMNI_SDMA_RING_DWORDS;i++)r->buf[i]=0u;
    r->wptr=0u;r->rptr=0u;r->submitted=0u;
}
uint32_t amni_sdma_header(uint32_t opcode, uint32_t sub_op){
    return ((opcode&0xFFu)<<0)|((sub_op&0xFFu)<<8);
}
static int ring_push(amni_sdma_ring_t* r, uint32_t dw){
    uint32_t nxt=(r->wptr+1u)%AMNI_SDMA_RING_DWORDS;
    return (nxt==r->rptr)?0:(r->buf[r->wptr]=dw,r->wptr=nxt,1);
}
int amni_sdma_copy_linear(amni_sdma_ring_t* r, uint64_t src, uint64_t dst, uint32_t bytes){
    if(!r||bytes==0u)return 0;
    if(!ring_push(r,amni_sdma_header(AMNI_SDMA_OP_COPY,AMNI_SDMA_SUB_COPY_LINEAR)))return 0;
    if(!ring_push(r,bytes-1u))return 0;
    if(!ring_push(r,0u))return 0;
    if(!ring_push(r,(uint32_t)(src&0xFFFFFFFFu)))return 0;
    if(!ring_push(r,(uint32_t)(src>>32)))return 0;
    if(!ring_push(r,(uint32_t)(dst&0xFFFFFFFFu)))return 0;
    return ring_push(r,(uint32_t)(dst>>32));
}
int amni_sdma_submit(amni_sdma_ring_t* r){
    if(!r)return 0;
    r->submitted=r->wptr;
    r->rptr=r->wptr;
    return 1;
}
