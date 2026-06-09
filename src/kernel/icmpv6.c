#include <string.h>
#include "amni_core/icmpv6.h"
static uint16_t cksum(const uint8_t* p, uint32_t n){
    uint32_t s=0u;
    for(uint32_t i=0;i+1u<n;i+=2u)s+=((uint32_t)p[i]<<8)|p[i+1];
    if(n&1u)s+=(uint32_t)p[n-1]<<8;
    while(s>>16)s=(s&0xFFFFu)+(s>>16);
    return (uint16_t)~s;
}
void amni_icmpv6_init(amni_icmpv6_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_icmpv6_build_ns(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* target, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!target||!out)return 0;
    if(amni_ipv6_is_multicast(target)){ctx->rejected_multicast_target++;return 0;}
    if(cap<24u)return 0;
    memset(out,0,24);
    out[0]=AMNI_ICMPV6_TYPE_NS;
    out[1]=0u;
    memcpy(out+8,target->bytes,16);
    uint16_t c=cksum(out,24);
    out[2]=(uint8_t)(c>>8);
    out[3]=(uint8_t)c;
    if(out_len)*out_len=24u;
    ctx->ns_sent++;
    return 1;
}
int amni_icmpv6_build_na(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* target, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!target||!out||cap<24u)return 0;
    memset(out,0,24);
    out[0]=AMNI_ICMPV6_TYPE_NA;
    out[4]=0x60u;
    memcpy(out+8,target->bytes,16);
    uint16_t c=cksum(out,24);
    out[2]=(uint8_t)(c>>8);
    out[3]=(uint8_t)c;
    if(out_len)*out_len=24u;
    ctx->na_sent++;
    return 1;
}
int amni_icmpv6_build_rs(amni_icmpv6_ctx_t* ctx, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!out||cap<8u)return 0;
    memset(out,0,8);
    out[0]=AMNI_ICMPV6_TYPE_RS;
    uint16_t c=cksum(out,8);
    out[2]=(uint8_t)(c>>8);
    out[3]=(uint8_t)c;
    if(out_len)*out_len=8u;
    ctx->rs_sent++;
    return 1;
}
int amni_icmpv6_slaac_add_prefix(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* prefix, uint32_t plen, uint32_t valid, uint32_t preferred){
    if(!ctx||!prefix)return 0;
    if(plen>128u){ctx->rejected_prefix_len++;return 0;}
    for(uint32_t i=0;i<AMNI_ICMPV6_PREFIX_MAX;i++){
        if(!ctx->prefixes[i].in_use){
            ctx->prefixes[i].prefix=*prefix;
            ctx->prefixes[i].prefix_len=plen;
            ctx->prefixes[i].valid_sec=valid;
            ctx->prefixes[i].preferred_sec=preferred;
            ctx->prefixes[i].in_use=1u;
            return 1;
        }
    }
    return 0;
}
int amni_icmpv6_parse_ra(amni_icmpv6_ctx_t* ctx, const uint8_t* pkt, uint32_t len, uint8_t hop_limit){
    if(!ctx||!pkt||len<16u)return 0;
    if(hop_limit!=AMNI_ICMPV6_ND_HOP_LIMIT){ctx->rejected_hop_limit++;return 0;}
    if(pkt[0]!=AMNI_ICMPV6_TYPE_RA)return 0;
    uint32_t off=16u;
    while(off+2u<=len){
        uint8_t opt_type=pkt[off];
        uint8_t opt_len=pkt[off+1];
        if(opt_len==0u||off+(uint32_t)opt_len*8u>len)break;
        if(opt_type==3u&&opt_len==4u){
            uint8_t plen=pkt[off+2];
            uint32_t valid=((uint32_t)pkt[off+4]<<24)|((uint32_t)pkt[off+5]<<16)|((uint32_t)pkt[off+6]<<8)|pkt[off+7];
            uint32_t pref=((uint32_t)pkt[off+8]<<24)|((uint32_t)pkt[off+9]<<16)|((uint32_t)pkt[off+10]<<8)|pkt[off+11];
            amni_ipv6_addr_t prefix;
            memcpy(prefix.bytes,pkt+off+16,16);
            amni_icmpv6_slaac_add_prefix(ctx,&prefix,plen,valid,pref);
        }
        off+=(uint32_t)opt_len*8u;
    }
    ctx->ra_received++;
    return 1;
}
int amni_icmpv6_handle_echo(amni_icmpv6_ctx_t* ctx, const uint8_t* req, uint32_t len, uint8_t* reply, uint32_t reply_cap, uint32_t* reply_len){
    if(!ctx||!req||!reply||len<8u||reply_cap<len)return 0;
    if(req[0]!=AMNI_ICMPV6_TYPE_ECHO_REQ)return 0;
    memcpy(reply,req,len);
    reply[0]=AMNI_ICMPV6_TYPE_ECHO_REP;
    reply[2]=0u;reply[3]=0u;
    uint16_t c=cksum(reply,len);
    reply[2]=(uint8_t)(c>>8);
    reply[3]=(uint8_t)c;
    if(reply_len)*reply_len=len;
    ctx->echo_req_received++;
    ctx->echo_reply_sent++;
    return 1;
}
uint32_t amni_icmpv6_prefix_count(const amni_icmpv6_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_ICMPV6_PREFIX_MAX;i++)if(ctx->prefixes[i].in_use)n++;
    return n;
}
