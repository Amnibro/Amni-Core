#include <stdio.h>
#include <stdint.h>
#include "amni_core/pm4.h"
int main(void){
    amni_pm4_ring_t r;
    amni_pm4_ring_init(&r);
    amni_pm4_write_nop(&r,4);
    amni_pm4_write_clear(&r,0xFF0080FFu);
    amni_pm4_write_dispatch(&r,8,4,1);
    uint32_t end=r.wptr;
    int fails=0,pkts=0;
    uint32_t i=0;
    while(i<end){
        uint32_t h=r.buf[i];
        uint32_t type=h>>30,count=(h>>16)&0x3FFFu,op=(h>>8)&0xFFu,body=count+1u;
        printf("packet %d @%u: type=%u op=0x%02X count=%u body=%u\n",pkts,i,type,op,count,body);
        if(type!=3u){printf("  FAIL: type!=3\n");fails++;}
        if(i+1u+body>end){printf("  FAIL: body overruns ring\n");fails++;}
        i+=1u+body;pkts++;
    }
    if(i!=end){printf("FAIL: parsed %u dwords != wptr %u (packets misaligned)\n",i,end);fails++;}
    uint32_t nop_h=r.buf[0],clr_h=r.buf[4],dsp_h=r.buf[6];
    if(((nop_h>>8)&0xFFu)!=AMNI_PM4_OP_NOP||((nop_h>>16)&0x3FFFu)!=2u){printf("FAIL: nop count\n");fails++;}
    if(((clr_h>>8)&0xFFu)!=AMNI_PM4_OP_CLEAR_STATE||((clr_h>>16)&0x3FFFu)!=0u){printf("FAIL: clear count\n");fails++;}
    if(((dsp_h>>8)&0xFFu)!=AMNI_PM4_OP_DISPATCH_DIRECT||((dsp_h>>16)&0x3FFFu)!=3u){printf("FAIL: dispatch count\n");fails++;}
    if(r.buf[7]!=8u||r.buf[8]!=4u||r.buf[9]!=1u||r.buf[10]!=AMNI_PM4_DISPATCH_INITIATOR){printf("FAIL: dispatch body\n");fails++;}
    printf("%d packets parsed, %d failures\n",pkts,fails);
    if(fails==0){printf("PASS: PM4 ring is PACKET3-conformant (count==body-1, no misalignment)\n");return 0;}
    return 1;
}
