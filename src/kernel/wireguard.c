#include <string.h>
#include "amni_core/wireguard.h"
static int pk_eq(const uint8_t* a, const uint8_t* b){for(uint32_t i=0;i<AMNI_WG_PUBKEY_BYTES;i++)if(a[i]!=b[i])return 0;return 1;}
static int prefix_match(const amni_ipv6_addr_t* addr, const amni_ipv6_addr_t* pfx, uint32_t pl){
    uint32_t full=pl/8u;
    for(uint32_t i=0;i<full;i++)if(addr->bytes[i]!=pfx->bytes[i])return 0;
    uint32_t rem=pl%8u;
    if(rem==0u)return 1;
    uint8_t mask=(uint8_t)(0xFFu<<(8u-rem));
    return (addr->bytes[full]&mask)==(pfx->bytes[full]&mask);
}
static amni_wg_peer_t* find_peer_by_pk(amni_wg_ctx_t* ctx, const uint8_t* pk){
    for(uint32_t i=0;i<AMNI_WG_PEERS_MAX;i++)if(ctx->peers[i].in_use&&pk_eq(ctx->peers[i].pubkey,pk))return &ctx->peers[i];
    return 0;
}
static amni_wg_peer_t* find_peer_by_id(amni_wg_ctx_t* ctx, uint32_t id){
    if(id==0u)return 0;
    for(uint32_t i=0;i<AMNI_WG_PEERS_MAX;i++)if(ctx->peers[i].in_use&&ctx->peers[i].id==id)return &ctx->peers[i];
    return 0;
}
void amni_wg_init(amni_wg_ctx_t* ctx, const uint8_t local_pubkey[32]){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
    if(local_pubkey)memcpy(ctx->local_pubkey,local_pubkey,AMNI_WG_PUBKEY_BYTES);
}
uint32_t amni_wg_peer_add(amni_wg_ctx_t* ctx, const uint8_t pubkey[32], const uint8_t* psk, uint32_t psk_len){
    if(!ctx||!pubkey)return 0u;
    for(uint32_t i=0;i<AMNI_WG_PEERS_MAX;i++){
        if(!ctx->peers[i].in_use){
            amni_wg_peer_t* p=&ctx->peers[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->id=ctx->next_id++;
            memcpy(p->pubkey,pubkey,AMNI_WG_PUBKEY_BYTES);
            if(psk&&psk_len==AMNI_WG_PSK_BYTES){memcpy(p->psk,psk,AMNI_WG_PSK_BYTES);p->has_psk=1u;}
            return p->id;
        }
    }
    return 0u;
}
int amni_wg_peer_allow(amni_wg_ctx_t* ctx, uint32_t id, const amni_ipv6_addr_t* prefix, uint32_t prefix_len){
    amni_wg_peer_t* p=find_peer_by_id(ctx,id);
    if(!p||!prefix||prefix_len>128u)return 0;
    for(uint32_t i=0;i<AMNI_WG_ALLOWED_IPS_MAX;i++){
        if(!p->allowed[i].in_use){
            p->allowed[i].prefix=*prefix;
            p->allowed[i].prefix_len=prefix_len;
            p->allowed[i].in_use=1u;
            return 1;
        }
    }
    return 0;
}
int amni_wg_handshake(amni_wg_ctx_t* ctx, const uint8_t peer_pubkey[32], uint64_t counter){
    if(!ctx||!peer_pubkey)return 0;
    amni_wg_peer_t* p=find_peer_by_pk(ctx,peer_pubkey);
    if(!p){ctx->rejected_unknown_peer++;return 0;}
    if(counter<=p->last_counter){ctx->rejected_replay++;return 0;}
    p->last_counter=counter;
    p->last_handshake_ms=ctx->now_ms;
    ctx->handshakes_ok++;
    return 1;
}
static int peer_allows(amni_wg_peer_t* p, const amni_ipv6_addr_t* addr){
    for(uint32_t i=0;i<AMNI_WG_ALLOWED_IPS_MAX;i++)if(p->allowed[i].in_use&&prefix_match(addr,&p->allowed[i].prefix,p->allowed[i].prefix_len))return 1;
    return 0;
}
int amni_wg_rx(amni_wg_ctx_t* ctx, uint32_t peer_id, const amni_ipv6_addr_t* src, uint32_t bytes){
    amni_wg_peer_t* p=find_peer_by_id(ctx,peer_id);
    if(!p||!src)return 0;
    if(!peer_allows(p,src)){ctx->rejected_allowed_ip++;return 0;}
    p->rx_bytes+=bytes;
    return 1;
}
int amni_wg_tx(amni_wg_ctx_t* ctx, uint32_t peer_id, const amni_ipv6_addr_t* dst, uint32_t bytes){
    amni_wg_peer_t* p=find_peer_by_id(ctx,peer_id);
    if(!p||!dst)return 0;
    if(!peer_allows(p,dst)){ctx->rejected_allowed_ip++;return 0;}
    p->tx_bytes+=bytes;
    return 1;
}
uint32_t amni_wg_peer_count(const amni_wg_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_WG_PEERS_MAX;i++)if(ctx->peers[i].in_use)n++;
    return n;
}
