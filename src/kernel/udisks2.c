#include <string.h>
#include "amni_core/udisks2.h"
static void amni_ud_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_ud_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_ud_init(amni_ud_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_ud_dev_t* amni_ud_find(amni_ud_ctx_t* ctx, const char* dev){
    for(uint32_t i=0;i<AMNI_UD_MAX;i++)if(ctx->devs[i].in_use&&amni_ud_eq(ctx->devs[i].dev,dev))return &ctx->devs[i];
    return 0;
}
int amni_ud_attach(amni_ud_ctx_t* ctx, const char* dev, const char* fs, uint64_t size){
    if(!ctx||!dev||!fs||!dev[0])return 0;
    if(amni_ud_find(ctx,dev)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_UD_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_ud_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->present=1u;d->size_bytes=size;
            amni_ud_cpy(d->dev,dev,AMNI_UD_PATH_MAX);
            amni_ud_cpy(d->fs,fs,AMNI_UD_FS_MAX);
            ctx->attaches++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_ud_detach(amni_ud_ctx_t* ctx, const char* dev){
    if(!ctx||!dev)return 0;
    amni_ud_dev_t* d=amni_ud_find(ctx,dev);
    if(!d){ctx->rejected_unknown++;return 0;}
    if(d->mounted)ctx->unmounts++;
    d->in_use=0u;d->present=0u;d->mounted=0u;
    ctx->detaches++;
    return 1;
}
int amni_ud_mount(amni_ud_ctx_t* ctx, const char* dev, const char* mount_point){
    if(!ctx||!dev||!mount_point||!mount_point[0])return 0;
    amni_ud_dev_t* d=amni_ud_find(ctx,dev);
    if(!d){ctx->rejected_unknown++;return 0;}
    if(!d->present){ctx->rejected_not_present++;return 0;}
    if(d->mounted){ctx->rejected_already_mounted++;return 0;}
    d->mounted=1u;
    amni_ud_cpy(d->mount_point,mount_point,AMNI_UD_MNT_MAX);
    ctx->mounts++;
    return 1;
}
int amni_ud_unmount(amni_ud_ctx_t* ctx, const char* dev){
    if(!ctx||!dev)return 0;
    amni_ud_dev_t* d=amni_ud_find(ctx,dev);
    if(!d){ctx->rejected_unknown++;return 0;}
    if(!d->mounted){ctx->rejected_not_mounted++;return 0;}
    d->mounted=0u;d->mount_point[0]=0;
    ctx->unmounts++;
    return 1;
}
uint32_t amni_ud_count(const amni_ud_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_UD_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
