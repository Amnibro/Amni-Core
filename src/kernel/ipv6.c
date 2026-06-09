#include <string.h>
#include "amni_core/ipv6.h"
static int hex_val(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
static int is_hex(char c){return hex_val(c)>=0;}
void amni_ipv6_ctx_init(amni_ipv6_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_ipv6_parse(amni_ipv6_ctx_t* ctx, const char* str, amni_ipv6_addr_t* out){
    if(!str||!out){if(ctx)ctx->parse_fail++;return 0;}
    memset(out,0,sizeof(*out));
    uint16_t left[8]={0};
    uint16_t right[8]={0};
    uint32_t lcount=0u;
    uint32_t rcount=0u;
    uint32_t saw_dc=0u;
    const char* p=str;
    uint16_t* cur=left;
    uint32_t* ccount=&lcount;
    if(p[0]==':'&&p[1]==':'){saw_dc=1u;p+=2;cur=right;ccount=&rcount;if(!*p){memcpy(out->bytes,left,16);if(ctx)ctx->parse_ok++;return 1;}}
    while(*p){
        if(*p==':'){if(ctx)ctx->parse_fail++;return 0;}
        uint32_t hexd=0u;
        uint32_t val=0u;
        while(is_hex(*p)&&hexd<4u){val=(val<<4)|(uint32_t)hex_val(*p);p++;hexd++;}
        if(hexd==0u){if(ctx)ctx->parse_fail++;return 0;}
        if(*ccount>=8u){if(ctx)ctx->parse_fail++;return 0;}
        cur[(*ccount)++]=(uint16_t)val;
        if(*p==0)break;
        if(*p!=':'){if(ctx)ctx->parse_fail++;return 0;}
        p++;
        if(*p==':'){
            if(saw_dc){if(ctx)ctx->parse_fail++;return 0;}
            saw_dc=1u;
            p++;
            cur=right;
            ccount=&rcount;
            if(*p==0)break;
        }
    }
    if(!saw_dc&&lcount!=8u){if(ctx)ctx->parse_fail++;return 0;}
    if(saw_dc&&lcount+rcount>7u){if(ctx)ctx->parse_fail++;return 0;}
    uint16_t full[8]={0};
    for(uint32_t i=0;i<lcount;i++)full[i]=left[i];
    uint32_t gap=8u-lcount-rcount;
    for(uint32_t i=0;i<rcount;i++)full[lcount+gap+i]=right[i];
    for(uint32_t i=0;i<8;i++){out->bytes[i*2]=(uint8_t)(full[i]>>8);out->bytes[i*2+1]=(uint8_t)(full[i]&0xFFu);}
    if(ctx)ctx->parse_ok++;
    return 1;
}
static void put_hex16(uint16_t v, char* out, uint32_t* pos){
    static const char d[]="0123456789abcdef";
    char tmp[4];
    uint32_t n=0u;
    if(v==0u){tmp[n++]='0';}
    else{while(v){tmp[n++]=d[v&0xFu];v>>=4;}}
    for(uint32_t i=0;i<n;i++)out[(*pos)++]=tmp[n-1u-i];
}
int amni_ipv6_format(const amni_ipv6_addr_t* addr, char* out, uint32_t cap){
    if(!addr||!out||cap<AMNI_IPV6_STR_MAX)return 0;
    uint16_t g[8];
    for(uint32_t i=0;i<8;i++)g[i]=(uint16_t)((addr->bytes[i*2]<<8)|addr->bytes[i*2+1]);
    int32_t best_s=-1;
    uint32_t best_l=0u;
    for(uint32_t i=0;i<8;){
        if(g[i]==0u){
            uint32_t j=i;
            while(j<8&&g[j]==0u)j++;
            uint32_t len=j-i;
            if(len>1u&&len>best_l){best_l=len;best_s=(int32_t)i;}
            i=j;
        }else i++;
    }
    uint32_t pos=0u;
    uint32_t i=0u;
    while(i<8u){
        if((int32_t)i==best_s){
            out[pos++]=':';
            out[pos++]=':';
            i+=best_l;
            continue;
        }
        if(i>0u&&(pos==0u||out[pos-1]!=':'))out[pos++]=':';
        put_hex16(g[i],out,&pos);
        i++;
    }
    if(pos>=cap)return 0;
    out[pos]='\0';
    return 1;
}
int amni_ipv6_eq(const amni_ipv6_addr_t* a, const amni_ipv6_addr_t* b){return a&&b&&memcmp(a->bytes,b->bytes,16)==0;}
int amni_ipv6_is_unspecified(const amni_ipv6_addr_t* a){
    if(!a)return 0;
    for(uint32_t i=0;i<16;i++)if(a->bytes[i])return 0;
    return 1;
}
int amni_ipv6_is_loopback(const amni_ipv6_addr_t* a){
    if(!a)return 0;
    for(uint32_t i=0;i<15;i++)if(a->bytes[i])return 0;
    return a->bytes[15]==1u;
}
int amni_ipv6_is_multicast(const amni_ipv6_addr_t* a){return a&&a->bytes[0]==0xFFu;}
int amni_ipv6_is_link_local(const amni_ipv6_addr_t* a){return a&&a->bytes[0]==0xFEu&&(a->bytes[1]&0xC0u)==0x80u;}
int amni_ipv6_header_build(const amni_ipv6_addr_t* src, const amni_ipv6_addr_t* dst, uint16_t payload_len, uint8_t next_header, uint8_t hop_limit, uint8_t* out, uint32_t cap, amni_ipv6_ctx_t* ctx){
    if(!src||!dst||!out||cap<AMNI_IPV6_HEADER_BYTES)return 0;
    out[0]=0x60u;
    out[1]=0x00u;
    out[2]=0x00u;
    out[3]=0x00u;
    out[4]=(uint8_t)(payload_len>>8);
    out[5]=(uint8_t)(payload_len&0xFFu);
    out[6]=next_header;
    out[7]=hop_limit;
    memcpy(&out[8],src->bytes,16);
    memcpy(&out[24],dst->bytes,16);
    if(ctx)ctx->headers_built++;
    return AMNI_IPV6_HEADER_BYTES;
}
int amni_ipv6_header_parse(const uint8_t* buf, uint32_t len, amni_ipv6_header_t* out, amni_ipv6_ctx_t* ctx){
    if(!buf||!out||len<AMNI_IPV6_HEADER_BYTES)return 0;
    if((buf[0]>>4)!=6u)return 0;
    memcpy(out->version_tc_fl,buf,4);
    out->payload_len[0]=buf[4];
    out->payload_len[1]=buf[5];
    out->next_header=buf[6];
    out->hop_limit=buf[7];
    memcpy(out->src.bytes,&buf[8],16);
    memcpy(out->dst.bytes,&buf[24],16);
    if(ctx)ctx->headers_parsed++;
    return 1;
}
int amni_ipv6_neigh_add(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip, const uint8_t mac[6], uint32_t state){
    if(!ctx||!ip||!mac)return 0;
    amni_ipv6_neighbor_t* e=amni_ipv6_neigh_find(ctx,ip);
    if(!e){
        for(uint32_t i=0;i<AMNI_IPV6_NEIGHBORS_MAX;i++)if(!ctx->entries[i].in_use){e=&ctx->entries[i];break;}
        if(!e){
            uint32_t oldest=0u;
            uint64_t t=ctx->entries[0].last_seen_ms;
            for(uint32_t i=1;i<AMNI_IPV6_NEIGHBORS_MAX;i++)if(ctx->entries[i].last_seen_ms<t){t=ctx->entries[i].last_seen_ms;oldest=i;}
            e=&ctx->entries[oldest];
            ctx->evictions++;
        }else ctx->count++;
        memset(e,0,sizeof(*e));
        e->ip=*ip;
        e->in_use=1u;
        ctx->adds++;
    }
    memcpy(e->mac,mac,6);
    e->state=state;
    e->last_seen_ms=ctx->now_ms;
    return 1;
}
amni_ipv6_neighbor_t* amni_ipv6_neigh_find(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip){
    if(!ctx||!ip)return 0;
    ctx->lookups++;
    for(uint32_t i=0;i<AMNI_IPV6_NEIGHBORS_MAX;i++){
        amni_ipv6_neighbor_t* e=&ctx->entries[i];
        if(e->in_use&&amni_ipv6_eq(&e->ip,ip)){e->hits++;return e;}
    }
    ctx->misses++;
    return 0;
}
int amni_ipv6_neigh_touch(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip, uint32_t state){
    amni_ipv6_neighbor_t* e=amni_ipv6_neigh_find(ctx,ip);
    if(!e)return 0;
    e->state=state;
    e->last_seen_ms=ctx->now_ms;
    return 1;
}
void amni_ipv6_tick(amni_ipv6_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
    for(uint32_t i=0;i<AMNI_IPV6_NEIGHBORS_MAX;i++){
        amni_ipv6_neighbor_t* e=&ctx->entries[i];
        if(!e->in_use)continue;
        uint64_t age=ctx->now_ms-e->last_seen_ms;
        if(e->state==AMNI_IPV6_NEIGH_REACHABLE&&age>30000ull)e->state=AMNI_IPV6_NEIGH_STALE;
        else if(e->state==AMNI_IPV6_NEIGH_STALE&&age>60000ull)e->state=AMNI_IPV6_NEIGH_PROBE;
    }
}
