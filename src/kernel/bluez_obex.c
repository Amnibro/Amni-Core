#include <string.h>
#include "amni_core/bluez_obex.h"
static int amni_obex_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_obex_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_obex_init(amni_obex_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_obex_xfer_t* amni_obex_find(amni_obex_ctx_t* ctx, const char* addr){
    if(!ctx||!addr)return 0;
    for(uint32_t i=0;i<AMNI_OBEX_MAX;i++)if(ctx->xfers[i].in_use&&amni_obex_streq(ctx->xfers[i].addr,addr))return &ctx->xfers[i];
    return 0;
}
int amni_obex_start(amni_obex_ctx_t* ctx, const char* addr, const char* path, uint64_t bytes_total){
    if(!ctx||!addr||!path||!addr[0])return 0;
    if(!path[0]){ctx->rejected_empty_path++;return 0;}
    if(amni_obex_find(ctx,addr)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_OBEX_MAX;i++){
        if(!ctx->xfers[i].in_use){
            amni_obex_xfer_t* x=&ctx->xfers[i];
            memset(x,0,sizeof(*x));
            x->in_use=1u;x->state=AMNI_OBEX_STATE_SENDING;x->bytes_total=bytes_total;
            amni_obex_strcpy(x->addr,addr,AMNI_OBEX_ADDR_MAX);
            amni_obex_strcpy(x->path,path,AMNI_OBEX_PATH_MAX);
            ctx->starts++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_obex_progress(amni_obex_ctx_t* ctx, const char* addr, uint64_t bytes_delta){
    amni_obex_xfer_t* x=amni_obex_find(ctx,addr);
    if(!x){if(ctx)ctx->rejected_unknown++;return 0;}
    if(x->state!=AMNI_OBEX_STATE_SENDING)return 0;
    x->bytes_sent+=bytes_delta;
    if(x->bytes_sent>x->bytes_total)x->bytes_sent=x->bytes_total;
    return 1;
}
int amni_obex_complete(amni_obex_ctx_t* ctx, const char* addr){
    amni_obex_xfer_t* x=amni_obex_find(ctx,addr);
    if(!x){if(ctx)ctx->rejected_unknown++;return 0;}
    x->state=AMNI_OBEX_STATE_DONE;
    x->bytes_sent=x->bytes_total;
    ctx->completes++;
    return 1;
}
int amni_obex_fail(amni_obex_ctx_t* ctx, const char* addr){
    amni_obex_xfer_t* x=amni_obex_find(ctx,addr);
    if(!x){if(ctx)ctx->rejected_unknown++;return 0;}
    x->state=AMNI_OBEX_STATE_FAILED;
    ctx->fails++;
    return 1;
}
uint32_t amni_obex_active_count(const amni_obex_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_OBEX_MAX;i++)if(ctx->xfers[i].in_use&&ctx->xfers[i].state==AMNI_OBEX_STATE_SENDING)n++;
    return n;
}
