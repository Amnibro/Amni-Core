#include "amni_core/pm4.h"
void amni_pm4_ring_init(amni_pm4_ring_t* r){
    if(!r)return;
    for(uint32_t i=0;i<AMNI_PM4_RING_DWORDS;i++)r->buf[i]=0u;
    r->wptr=0u;r->rptr=0u;r->submitted=0u;
}
uint32_t amni_pm4_header(uint32_t opcode, uint32_t count){
    return (AMNI_PM4_TYPE_3<<30)|((count&0x3FFFu)<<16)|((opcode&0xFFu)<<8);
}
static int ring_push(amni_pm4_ring_t* r, uint32_t dw){
    uint32_t nxt=(r->wptr+1u)%AMNI_PM4_RING_DWORDS;
    return (nxt==r->rptr)?0:(r->buf[r->wptr]=dw,r->wptr=nxt,1);
}
int amni_pm4_write_nop(amni_pm4_ring_t* r, uint32_t dwords){
    if(!r||dwords<2u||dwords>0x4001u)return 0;
    if(!ring_push(r,amni_pm4_header(AMNI_PM4_OP_NOP,dwords-2u)))return 0;
    for(uint32_t i=0;i<dwords-1u;i++)if(!ring_push(r,0u))return 0;
    return 1;
}
int amni_pm4_write_clear(amni_pm4_ring_t* r, uint32_t rgba){
    if(!r)return 0;
    if(!ring_push(r,amni_pm4_header(AMNI_PM4_OP_CLEAR_STATE,0u)))return 0;
    return ring_push(r,rgba);
}
int amni_pm4_write_dispatch(amni_pm4_ring_t* r, uint32_t gx, uint32_t gy, uint32_t gz){
    if(!r)return 0;
    if(!ring_push(r,amni_pm4_header(AMNI_PM4_OP_DISPATCH_DIRECT,3u)))return 0;
    if(!ring_push(r,gx))return 0;
    if(!ring_push(r,gy))return 0;
    if(!ring_push(r,gz))return 0;
    return ring_push(r,AMNI_PM4_DISPATCH_INITIATOR);
}
int amni_pm4_submit(amni_pm4_ring_t* r){
    if(!r)return 0;
    r->submitted=r->wptr;
    r->rptr=r->wptr;
    return 1;
}
