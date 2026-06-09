#include <string.h>
#include "amni_core/bolt.h"
static int amni_bolt_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_bolt_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_bolt_init(amni_bolt_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_bolt_dev_t* amni_bolt_find(amni_bolt_ctx_t* ctx, const char* uuid){
    if(!ctx||!uuid)return 0;
    for(uint32_t i=0;i<AMNI_BOLT_MAX;i++)if(ctx->devs[i].in_use&&amni_bolt_streq(ctx->devs[i].uuid,uuid))return &ctx->devs[i];
    return 0;
}
int amni_bolt_enroll(amni_bolt_ctx_t* ctx, const char* uuid, const char* vendor, uint32_t policy){
    if(!ctx||!uuid||!vendor||!uuid[0])return 0;
    if(policy>AMNI_BOLT_POLICY_NONE){ctx->rejected_bad_policy++;return 0;}
    if(amni_bolt_find(ctx,uuid)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_BOLT_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_bolt_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->enrolled=1u;d->policy=policy;
            if(policy==AMNI_BOLT_POLICY_AUTO)d->authorized=1u;
            amni_bolt_strcpy(d->uuid,uuid,AMNI_BOLT_UUID_MAX);
            amni_bolt_strcpy(d->vendor,vendor,AMNI_BOLT_VENDOR_MAX);
            ctx->enrolls++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_bolt_authorize(amni_bolt_ctx_t* ctx, const char* uuid){
    amni_bolt_dev_t* d=amni_bolt_find(ctx,uuid);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!d->enrolled){ctx->rejected_not_enrolled++;return 0;}
    d->authorized=1u;ctx->authorizes++;return 1;
}
int amni_bolt_forget(amni_bolt_ctx_t* ctx, const char* uuid){
    amni_bolt_dev_t* d=amni_bolt_find(ctx,uuid);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(d,0,sizeof(*d));ctx->forgets++;return 1;
}
uint32_t amni_bolt_count(const amni_bolt_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_BOLT_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
uint32_t amni_bolt_authorized_count(const amni_bolt_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_BOLT_MAX;i++)if(ctx->devs[i].in_use&&ctx->devs[i].authorized)n++;
    return n;
}
