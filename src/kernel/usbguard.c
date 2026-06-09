#include <string.h>
#include "amni_core/usbguard.h"
static void amni_usbguard_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_usbguard_init(amni_usbguard_ctx_t* ctx, uint32_t default_policy){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->default_policy=(default_policy==AMNI_USBGUARD_POLICY_ALLOW)?AMNI_USBGUARD_POLICY_ALLOW:AMNI_USBGUARD_POLICY_BLOCK;
}
static amni_usbguard_dev_t* amni_usbguard_find(amni_usbguard_ctx_t* ctx, uint32_t vid, uint32_t pid){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_USBGUARD_MAX;i++)if(ctx->devs[i].in_use&&ctx->devs[i].vendor_id==vid&&ctx->devs[i].product_id==pid)return &ctx->devs[i];
    return 0;
}
int amni_usbguard_enroll(amni_usbguard_ctx_t* ctx, const char* name, uint32_t vid, uint32_t pid){
    if(!ctx||!name||!name[0])return 0;
    if(amni_usbguard_find(ctx,vid,pid)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_USBGUARD_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_usbguard_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            d->vendor_id=vid;
            d->product_id=pid;
            amni_usbguard_strcpy(d->name,name,AMNI_USBGUARD_NAME_MAX);
            ctx->enrolls++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_usbguard_override(amni_usbguard_ctx_t* ctx, uint32_t vid, uint32_t pid, uint32_t policy){
    amni_usbguard_dev_t* d=amni_usbguard_find(ctx,vid,pid);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(policy!=AMNI_USBGUARD_POLICY_ALLOW&&policy!=AMNI_USBGUARD_POLICY_BLOCK){ctx->rejected_bad_policy++;return 0;}
    d->override_policy=policy;
    d->has_override=1u;
    return 1;
}
int amni_usbguard_apply(amni_usbguard_ctx_t* ctx, uint32_t vid, uint32_t pid){
    amni_usbguard_dev_t* d=amni_usbguard_find(ctx,vid,pid);
    if(!d){if(ctx)ctx->rejected_unknown++;return -1;}
    uint32_t eff=d->has_override?d->override_policy:ctx->default_policy;
    if(eff==AMNI_USBGUARD_POLICY_ALLOW){ctx->allows++;return 1;}
    ctx->blocks++;
    return 0;
}
uint32_t amni_usbguard_count(const amni_usbguard_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_USBGUARD_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
