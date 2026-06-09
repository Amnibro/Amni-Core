#include <string.h>
#include "amni_core/usbredir.h"
static void amni_ur_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_ur_init(amni_ur_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_ur_chan_t* amni_ur_find(amni_ur_ctx_t* ctx, uint32_t port){
    for(uint32_t i=0;i<AMNI_UR_MAX;i++)if(ctx->chans[i].in_use&&ctx->chans[i].port==port)return &ctx->chans[i];
    return 0;
}
int amni_ur_add(amni_ur_ctx_t* ctx, const char* host, uint32_t port, uint16_t vid, uint16_t pid){
    if(!ctx||!host||!host[0]||port==0u)return 0;
    if(amni_ur_find(ctx,port)){ctx->rejected_dup_port++;return 0;}
    for(uint32_t i=0;i<AMNI_UR_MAX;i++){
        if(!ctx->chans[i].in_use){
            amni_ur_chan_t* c=&ctx->chans[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->port=port;c->vid=vid;c->pid=pid;
            amni_ur_cpy(c->host,host,AMNI_UR_HOST_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_ur_connect(amni_ur_ctx_t* ctx, uint32_t port){
    if(!ctx)return 0;
    amni_ur_chan_t* c=amni_ur_find(ctx,port);
    if(!c){ctx->rejected_unknown++;return 0;}
    c->connected=1u;ctx->connects++;return 1;
}
int amni_ur_disconnect(amni_ur_ctx_t* ctx, uint32_t port){
    if(!ctx)return 0;
    amni_ur_chan_t* c=amni_ur_find(ctx,port);
    if(!c){ctx->rejected_unknown++;return 0;}
    if(!c->connected){ctx->rejected_not_connected++;return 0;}
    c->connected=0u;ctx->disconnects++;return 1;
}
int amni_ur_tx(amni_ur_ctx_t* ctx, uint32_t port, uint64_t bytes){
    if(!ctx)return 0;
    amni_ur_chan_t* c=amni_ur_find(ctx,port);
    if(!c){ctx->rejected_unknown++;return 0;}
    if(!c->connected){ctx->rejected_not_connected++;return 0;}
    c->bytes_tx+=bytes;ctx->tx_events++;return 1;
}
int amni_ur_rx(amni_ur_ctx_t* ctx, uint32_t port, uint64_t bytes){
    if(!ctx)return 0;
    amni_ur_chan_t* c=amni_ur_find(ctx,port);
    if(!c){ctx->rejected_unknown++;return 0;}
    if(!c->connected){ctx->rejected_not_connected++;return 0;}
    c->bytes_rx+=bytes;ctx->rx_events++;return 1;
}
uint32_t amni_ur_count(const amni_ur_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_UR_MAX;i++)if(ctx->chans[i].in_use)n++;
    return n;
}
