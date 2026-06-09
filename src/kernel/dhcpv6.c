#include <string.h>
#include "amni_core/dhcpv6.h"
static int duid_eq(const uint8_t* a, uint32_t al, const uint8_t* b, uint32_t bl){
    if(al!=bl)return 0;
    for(uint32_t i=0;i<al;i++)if(a[i]!=b[i])return 0;
    return 1;
}
void amni_dhcpv6_init(amni_dhcpv6_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_dhcpv6_offer(amni_dhcpv6_ctx_t* ctx, uint32_t xid, const uint8_t* duid, uint32_t duid_len, const amni_ipv6_addr_t* addr, uint32_t lifetime_sec){
    if(!ctx||!duid||!addr)return 0;
    if(xid==0u){ctx->rejected_xid++;return 0;}
    if(duid_len==0u||duid_len>AMNI_DHCPV6_DUID_MAX){ctx->rejected_duid++;return 0;}
    if(lifetime_sec==0u||lifetime_sec>AMNI_DHCPV6_LEASE_CAP_SEC){ctx->rejected_lifetime++;return 0;}
    ctx->solicits_received++;
    for(uint32_t i=0;i<AMNI_DHCPV6_LEASES_MAX;i++){
        if(!ctx->leases[i].in_use){
            amni_dhcpv6_lease_t* l=&ctx->leases[i];
            memset(l,0,sizeof(*l));
            l->in_use=1u;
            l->xid=xid;
            memcpy(l->duid,duid,duid_len);
            l->duid_len=duid_len;
            l->assigned=*addr;
            l->lifetime_sec=lifetime_sec;
            l->issued_at_ms=ctx->now_ms;
            ctx->replies_sent++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_dhcpv6_confirm(amni_dhcpv6_ctx_t* ctx, uint32_t xid, const uint8_t* duid, uint32_t duid_len){
    if(!ctx||!duid)return 0;
    for(uint32_t i=0;i<AMNI_DHCPV6_LEASES_MAX;i++){
        amni_dhcpv6_lease_t* l=&ctx->leases[i];
        if(l->in_use&&duid_eq(l->duid,l->duid_len,duid,duid_len)){
            if(l->xid!=xid){ctx->rejected_xid++;return 0;}
            ctx->replies_sent++;
            return 1;
        }
    }
    return 0;
}
int amni_dhcpv6_release(amni_dhcpv6_ctx_t* ctx, const uint8_t* duid, uint32_t duid_len){
    if(!ctx||!duid)return 0;
    for(uint32_t i=0;i<AMNI_DHCPV6_LEASES_MAX;i++){
        amni_dhcpv6_lease_t* l=&ctx->leases[i];
        if(l->in_use&&duid_eq(l->duid,l->duid_len,duid,duid_len)){memset(l,0,sizeof(*l));return 1;}
    }
    return 0;
}
uint32_t amni_dhcpv6_lease_count(const amni_dhcpv6_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DHCPV6_LEASES_MAX;i++)if(ctx->leases[i].in_use)n++;
    return n;
}
void amni_dhcpv6_advance(amni_dhcpv6_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
    uint64_t ds=delta_ms/1000ull;
    if(ds==0ull)return;
    for(uint32_t i=0;i<AMNI_DHCPV6_LEASES_MAX;i++){
        amni_dhcpv6_lease_t* l=&ctx->leases[i];
        if(!l->in_use)continue;
        if(l->lifetime_sec<=(uint32_t)ds){memset(l,0,sizeof(*l));continue;}
        l->lifetime_sec-=(uint32_t)ds;
    }
}
