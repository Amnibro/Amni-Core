#include <string.h>
#include "amni_core/vpn.h"
static void amni_vpn_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_vpn_init(amni_vpn_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_vpn_add(amni_vpn_ctx_t* ctx, const char* name, const char* endpoint){
    if(!ctx||!name||!name[0]||!endpoint||!endpoint[0])return 0u;
    for(uint32_t i=0;i<AMNI_VPN_MAX;i++){
        if(!ctx->tunnels[i].in_use){
            amni_vpn_tunnel_t* t=&ctx->tunnels[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;
            t->id=ctx->next_id++;
            amni_vpn_strcpy(t->name,name,AMNI_VPN_NAME_MAX);
            amni_vpn_strcpy(t->endpoint,endpoint,AMNI_VPN_ENDPOINT_MAX);
            t->state=AMNI_VPN_DOWN;
            return t->id;
        }
    }
    return 0u;
}
amni_vpn_tunnel_t* amni_vpn_find(amni_vpn_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_VPN_MAX;i++)if(ctx->tunnels[i].in_use&&ctx->tunnels[i].id==id)return &ctx->tunnels[i];
    return 0;
}
int amni_vpn_connect(amni_vpn_ctx_t* ctx, uint32_t id){
    amni_vpn_tunnel_t* t=amni_vpn_find(ctx,id);
    if(!t){if(ctx)ctx->rejected_unknown++;return 0;}
    if(t->state==AMNI_VPN_UP||t->state==AMNI_VPN_CONNECTING){ctx->rejected_already_up++;return 0;}
    t->state=AMNI_VPN_UP;
    ctx->connects++;
    return 1;
}
int amni_vpn_disconnect(amni_vpn_ctx_t* ctx, uint32_t id){
    amni_vpn_tunnel_t* t=amni_vpn_find(ctx,id);
    if(!t){if(ctx)ctx->rejected_unknown++;return 0;}
    if(t->state==AMNI_VPN_DOWN){ctx->rejected_already_down++;return 0;}
    t->state=AMNI_VPN_DOWN;
    ctx->disconnects++;
    return 1;
}
int amni_vpn_traffic(amni_vpn_ctx_t* ctx, uint32_t id, uint64_t rx, uint64_t tx){
    amni_vpn_tunnel_t* t=amni_vpn_find(ctx,id);
    if(!t||t->state!=AMNI_VPN_UP)return 0;
    t->bytes_rx+=rx;
    t->bytes_tx+=tx;
    return 1;
}
