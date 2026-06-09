#include <string.h>
#include "amni_core/sshd_server.h"
static void amni_sshds_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_sshds_valid(uint32_t k){return k<=AMNI_SSHDS_KEY_ECDSA;}
void amni_sshds_init(amni_sshds_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_sshds_add_hostkey(amni_sshds_ctx_t* ctx, uint32_t keytype, const char* fingerprint){
    if(!ctx||!fingerprint||!fingerprint[0])return 0;
    if(!amni_sshds_valid(keytype)){ctx->rejected_bad_keytype++;return 0;}
    for(uint32_t i=0;i<AMNI_SSHDS_HOSTKEY_MAX;i++){
        if(!ctx->hostkeys[i].in_use){
            amni_sshds_hostkey_t* h=&ctx->hostkeys[i];
            h->in_use=1u;h->keytype=keytype;
            amni_sshds_cpy(h->fingerprint,fingerprint,AMNI_SSHDS_FPRINT_MAX);
            ctx->hostkey_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_sshds_has_hostkey(const amni_sshds_ctx_t* ctx){
    for(uint32_t i=0;i<AMNI_SSHDS_HOSTKEY_MAX;i++)if(ctx->hostkeys[i].in_use)return 1;
    return 0;
}
int amni_sshds_listen(amni_sshds_ctx_t* ctx, uint16_t port){
    if(!ctx||port==0u)return 0;
    if(!amni_sshds_has_hostkey(ctx)){ctx->rejected_no_hostkey++;return 0;}
    for(uint32_t i=0;i<AMNI_SSHDS_PORT_MAX;i++)
        if(ctx->listeners[i].in_use&&ctx->listeners[i].port==port){ctx->rejected_dup_port++;return 0;}
    for(uint32_t i=0;i<AMNI_SSHDS_PORT_MAX;i++){
        if(!ctx->listeners[i].in_use){
            ctx->listeners[i].in_use=1u;ctx->listeners[i].port=port;
            ctx->listens++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static amni_sshds_listener_t* amni_sshds_find(amni_sshds_ctx_t* ctx, uint16_t port){
    for(uint32_t i=0;i<AMNI_SSHDS_PORT_MAX;i++)if(ctx->listeners[i].in_use&&ctx->listeners[i].port==port)return &ctx->listeners[i];
    return 0;
}
int amni_sshds_connect(amni_sshds_ctx_t* ctx, uint16_t port){
    if(!ctx)return 0;
    amni_sshds_listener_t* l=amni_sshds_find(ctx,port);
    if(!l){ctx->rejected_unknown++;return 0;}
    l->active_connections++;ctx->connections++;return 1;
}
int amni_sshds_disconnect(amni_sshds_ctx_t* ctx, uint16_t port){
    if(!ctx)return 0;
    amni_sshds_listener_t* l=amni_sshds_find(ctx,port);
    if(!l||l->active_connections==0u){if(l)ctx->rejected_unknown++;return 0;}
    l->active_connections--;return 1;
}
uint32_t amni_sshds_hostkey_count(const amni_sshds_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SSHDS_HOSTKEY_MAX;i++)if(ctx->hostkeys[i].in_use)n++;
    return n;
}
