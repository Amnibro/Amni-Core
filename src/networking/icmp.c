#include <string.h>
#include "amni_core/icmp.h"
uint16_t amni_icmp_checksum(const uint8_t* buf, uint32_t len){
    if(!buf||len==0u)return 0u;
    uint32_t sum=0u;
    for(uint32_t i=0;i+1<len;i+=2u)sum+=((uint32_t)buf[i]<<8)|buf[i+1];
    if(len&1u)sum+=((uint32_t)buf[len-1])<<8;
    while(sum>>16)sum=(sum&0xFFFFu)+(sum>>16);
    return (uint16_t)(~sum&0xFFFFu);
}
int amni_icmp_build_echo(uint16_t id, uint16_t seq, const uint8_t* payload, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!out||!out_len||out_cap<AMNI_ICMP_HDR_LEN+plen)return 0;
    out[0]=AMNI_ICMP_ECHO_REQUEST;
    out[1]=0u;
    out[2]=0u;out[3]=0u;
    out[4]=(uint8_t)(id>>8);out[5]=(uint8_t)(id&0xFFu);
    out[6]=(uint8_t)(seq>>8);out[7]=(uint8_t)(seq&0xFFu);
    if(payload&&plen>0u)memcpy(out+AMNI_ICMP_HDR_LEN,payload,plen);
    uint32_t total=AMNI_ICMP_HDR_LEN+plen;
    uint16_t cs=amni_icmp_checksum(out,total);
    out[2]=(uint8_t)(cs>>8);out[3]=(uint8_t)(cs&0xFFu);
    *out_len=total;
    return 1;
}
int amni_icmp_parse(const uint8_t* buf, uint32_t buf_len, amni_icmp_hdr_t* out_h, const uint8_t** out_payload, uint32_t* out_plen){
    if(!buf||buf_len<AMNI_ICMP_HDR_LEN||!out_h)return 0;
    out_h->type=buf[0];
    out_h->code=buf[1];
    out_h->checksum=(uint16_t)(((uint16_t)buf[2]<<8)|buf[3]);
    out_h->id=(uint16_t)(((uint16_t)buf[4]<<8)|buf[5]);
    out_h->seq=(uint16_t)(((uint16_t)buf[6]<<8)|buf[7]);
    if(out_payload)*out_payload=buf+AMNI_ICMP_HDR_LEN;
    if(out_plen)*out_plen=buf_len-AMNI_ICMP_HDR_LEN;
    return 1;
}
int amni_icmp_make_reply(const uint8_t* request, uint32_t req_len, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!request||req_len<AMNI_ICMP_HDR_LEN||!out||!out_len||out_cap<req_len)return 0;
    if(request[0]!=AMNI_ICMP_ECHO_REQUEST)return 0;
    memcpy(out,request,req_len);
    out[0]=AMNI_ICMP_ECHO_REPLY;
    out[2]=0u;out[3]=0u;
    uint16_t cs=amni_icmp_checksum(out,req_len);
    out[2]=(uint8_t)(cs>>8);out[3]=(uint8_t)(cs&0xFFu);
    *out_len=req_len;
    return 1;
}
