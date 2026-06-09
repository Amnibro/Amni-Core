#include <string.h>
#include "amni_core/fwupd.h"
static int amni_fwupd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_fwupd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_fwupd_init(amni_fwupd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_fwupd_dev_t* amni_fwupd_find(amni_fwupd_ctx_t* ctx, const char* guid){
    if(!ctx||!guid)return 0;
    for(uint32_t i=0;i<AMNI_FWUPD_MAX;i++)if(ctx->devs[i].in_use&&amni_fwupd_streq(ctx->devs[i].guid,guid))return &ctx->devs[i];
    return 0;
}
int amni_fwupd_enroll(amni_fwupd_ctx_t* ctx, const char* guid, const char* vendor, const char* current){
    if(!ctx||!guid||!vendor||!current||!guid[0])return 0;
    if(amni_fwupd_find(ctx,guid)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_FWUPD_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_fwupd_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            amni_fwupd_strcpy(d->guid,guid,AMNI_FWUPD_GUID_MAX);
            amni_fwupd_strcpy(d->vendor,vendor,AMNI_FWUPD_VENDOR_MAX);
            amni_fwupd_strcpy(d->current,current,AMNI_FWUPD_VER_MAX);
            ctx->enrolls++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_fwupd_stage(amni_fwupd_ctx_t* ctx, const char* guid, const char* new_version, uint64_t sig_hash){
    amni_fwupd_dev_t* d=amni_fwupd_find(ctx,guid);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(sig_hash==0ull){ctx->rejected_unsigned++;return 0;}
    d->pending=1u;
    d->sig_hash=sig_hash;
    amni_fwupd_strcpy(d->pending_ver,new_version,AMNI_FWUPD_VER_MAX);
    ctx->stages++;
    return 1;
}
int amni_fwupd_apply(amni_fwupd_ctx_t* ctx, const char* guid, uint64_t expected_sig){
    amni_fwupd_dev_t* d=amni_fwupd_find(ctx,guid);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!d->pending){ctx->rejected_no_pending++;return 0;}
    if(d->sig_hash!=expected_sig){ctx->rejected_bad_sig++;return 0;}
    amni_fwupd_strcpy(d->current,d->pending_ver,AMNI_FWUPD_VER_MAX);
    d->pending=0u;
    d->sig_hash=0ull;
    d->pending_ver[0]=0;
    ctx->applies++;
    return 1;
}
uint32_t amni_fwupd_count(const amni_fwupd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FWUPD_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
uint32_t amni_fwupd_pending_count(const amni_fwupd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FWUPD_MAX;i++)if(ctx->devs[i].in_use&&ctx->devs[i].pending)n++;
    return n;
}
