#include <string.h>
#include "amni_core/sane_scan.h"
static int amni_sane_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_sane_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_sane_init(amni_sane_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_sane_dev_t* amni_sane_find(amni_sane_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_SANE_MAX;i++)if(ctx->devs[i].in_use&&amni_sane_streq(ctx->devs[i].name,name))return &ctx->devs[i];
    return 0;
}
int amni_sane_add(amni_sane_ctx_t* ctx, const char* name, const char* vendor){
    if(!ctx||!name||!vendor||!name[0])return 0;
    if(amni_sane_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_SANE_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_sane_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            d->state=AMNI_SANE_DEV_IDLE;
            amni_sane_strcpy(d->name,name,AMNI_SANE_NAME_MAX);
            amni_sane_strcpy(d->vendor,vendor,AMNI_SANE_VENDOR_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_sane_begin(amni_sane_ctx_t* ctx, const char* name, uint32_t dpi){
    amni_sane_dev_t* d=amni_sane_find(ctx,name);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(d->state!=AMNI_SANE_DEV_IDLE){ctx->rejected_busy++;return 0;}
    if(dpi<75u||dpi>1200u){ctx->rejected_bad_dpi++;return 0;}
    d->state=AMNI_SANE_DEV_SCANNING;
    d->dpi=dpi;
    ctx->begins++;
    return 1;
}
int amni_sane_commit(amni_sane_ctx_t* ctx, const char* name){
    amni_sane_dev_t* d=amni_sane_find(ctx,name);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(d->state!=AMNI_SANE_DEV_SCANNING){ctx->rejected_not_scanning++;return 0;}
    d->state=AMNI_SANE_DEV_IDLE;
    d->pages++;
    ctx->commits++;
    return 1;
}
int amni_sane_abort(amni_sane_ctx_t* ctx, const char* name){
    amni_sane_dev_t* d=amni_sane_find(ctx,name);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(d->state!=AMNI_SANE_DEV_SCANNING){ctx->rejected_not_scanning++;return 0;}
    d->state=AMNI_SANE_DEV_IDLE;
    ctx->aborts++;
    return 1;
}
uint32_t amni_sane_count(const amni_sane_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SANE_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
uint32_t amni_sane_scanning_count(const amni_sane_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SANE_MAX;i++)if(ctx->devs[i].in_use&&ctx->devs[i].state==AMNI_SANE_DEV_SCANNING)n++;
    return n;
}
