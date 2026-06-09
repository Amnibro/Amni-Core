#include <string.h>
#include "amni_core/mtp.h"
static void amni_mtp_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mtp_init(amni_mtp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_xfer_id=1u;
}
static amni_mtp_device_t* amni_mtp_dev_find(amni_mtp_ctx_t* ctx, uint32_t device_id){
    if(!ctx||device_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_MTP_DEV_MAX;i++)if(ctx->devices[i].in_use&&ctx->devices[i].device_id==device_id)return &ctx->devices[i];
    return 0;
}
int amni_mtp_attach(amni_mtp_ctx_t* ctx, uint32_t device_id, const char* name){
    if(!ctx||device_id==0u||!name||!name[0])return 0;
    if(amni_mtp_dev_find(ctx,device_id)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_MTP_DEV_MAX;i++){
        if(!ctx->devices[i].in_use){
            amni_mtp_device_t* d=&ctx->devices[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            d->device_id=device_id;
            d->attached=1u;
            amni_mtp_strcpy(d->name,name,AMNI_MTP_NAME_MAX);
            ctx->attaches++;
            return 1;
        }
    }
    return 0;
}
int amni_mtp_detach(amni_mtp_ctx_t* ctx, uint32_t device_id){
    amni_mtp_device_t* d=amni_mtp_dev_find(ctx,device_id);
    if(!d)return 0;
    d->attached=0u;
    ctx->detaches++;
    return 1;
}
uint32_t amni_mtp_transfer(amni_mtp_ctx_t* ctx, uint32_t device_id, uint32_t direction_in, uint32_t bytes){
    amni_mtp_device_t* d=amni_mtp_dev_find(ctx,device_id);
    if(!d||!d->attached){if(ctx)ctx->rejected_no_device++;return 0u;}
    for(uint32_t i=0;i<AMNI_MTP_XFER_MAX;i++){
        if(!ctx->xfers[i].in_use){
            amni_mtp_xfer_t* x=&ctx->xfers[i];
            memset(x,0,sizeof(*x));
            x->in_use=1u;
            x->id=ctx->next_xfer_id++;
            x->device_id=device_id;
            x->direction_in=direction_in?1u:0u;
            x->bytes=bytes;
            x->state=AMNI_MTP_XFER_ACTIVE;
            ctx->xfers_started++;
            return x->id;
        }
    }
    return 0u;
}
amni_mtp_xfer_t* amni_mtp_find_xfer(amni_mtp_ctx_t* ctx, uint32_t xfer_id){
    if(!ctx||xfer_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_MTP_XFER_MAX;i++)if(ctx->xfers[i].in_use&&ctx->xfers[i].id==xfer_id)return &ctx->xfers[i];
    return 0;
}
int amni_mtp_complete(amni_mtp_ctx_t* ctx, uint32_t xfer_id){
    amni_mtp_xfer_t* x=amni_mtp_find_xfer(ctx,xfer_id);
    if(!x||x->state!=AMNI_MTP_XFER_ACTIVE)return 0;
    x->state=AMNI_MTP_XFER_DONE;
    ctx->xfers_done++;
    return 1;
}
int amni_mtp_cancel(amni_mtp_ctx_t* ctx, uint32_t xfer_id){
    amni_mtp_xfer_t* x=amni_mtp_find_xfer(ctx,xfer_id);
    if(!x||x->state!=AMNI_MTP_XFER_ACTIVE)return 0;
    x->state=AMNI_MTP_XFER_CANCELLED;
    ctx->xfers_cancelled++;
    return 1;
}
