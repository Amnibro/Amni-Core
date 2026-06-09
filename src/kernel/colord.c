#include <string.h>
#include "amni_core/colord.h"
static int amni_colord_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_colord_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_colord_init(amni_colord_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_colord_dev_t* amni_colord_find_dev(amni_colord_ctx_t* ctx, const char* id){
    if(!ctx||!id)return 0;
    for(uint32_t i=0;i<AMNI_COLORD_DEV_MAX;i++)if(ctx->devs[i].in_use&&amni_colord_streq(ctx->devs[i].device_id,id))return &ctx->devs[i];
    return 0;
}
static int amni_colord_find_profile_idx(amni_colord_dev_t* d, const char* pid){
    for(uint32_t i=0;i<AMNI_COLORD_PROF_MAX;i++)if(d->profiles[i].in_use&&amni_colord_streq(d->profiles[i].profile_id,pid))return (int)i;
    return -1;
}
int amni_colord_add_device(amni_colord_ctx_t* ctx, const char* device_id, uint32_t kind){
    if(!ctx||!device_id||!device_id[0])return 0;
    if(kind>AMNI_COLORD_KIND_WEBCAM){ctx->rejected_bad_kind++;return 0;}
    if(amni_colord_find_dev(ctx,device_id)){ctx->rejected_dup_dev++;return 0;}
    for(uint32_t i=0;i<AMNI_COLORD_DEV_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_colord_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->kind=kind;
            amni_colord_strcpy(d->device_id,device_id,AMNI_COLORD_ID_MAX);
            ctx->dev_adds++;
            return 1;
        }
    }
    ctx->rejected_full_dev++;
    return 0;
}
int amni_colord_bind_profile(amni_colord_ctx_t* ctx, const char* device_id, const char* profile_id, uint32_t colorspace){
    amni_colord_dev_t* d=amni_colord_find_dev(ctx,device_id);
    if(!d){if(ctx)ctx->rejected_unknown_dev++;return 0;}
    if(colorspace>AMNI_COLORD_CS_XYZ){ctx->rejected_bad_cs++;return 0;}
    if(amni_colord_find_profile_idx(d,profile_id)>=0){ctx->rejected_dup_profile++;return 0;}
    for(uint32_t i=0;i<AMNI_COLORD_PROF_MAX;i++){
        if(!d->profiles[i].in_use){
            d->profiles[i].in_use=1u;
            d->profiles[i].colorspace=colorspace;
            amni_colord_strcpy(d->profiles[i].profile_id,profile_id,AMNI_COLORD_ID_MAX);
            if(!d->has_default){d->default_profile_idx=i;d->has_default=1u;}
            ctx->profile_binds++;
            return 1;
        }
    }
    ctx->rejected_full_profile++;
    return 0;
}
int amni_colord_set_default(amni_colord_ctx_t* ctx, const char* device_id, const char* profile_id){
    amni_colord_dev_t* d=amni_colord_find_dev(ctx,device_id);
    if(!d){if(ctx)ctx->rejected_unknown_dev++;return 0;}
    int i=amni_colord_find_profile_idx(d,profile_id);
    if(i<0){ctx->rejected_unknown_profile++;return 0;}
    d->default_profile_idx=(uint32_t)i;d->has_default=1u;ctx->default_sets++;return 1;
}
uint32_t amni_colord_count(const amni_colord_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_COLORD_DEV_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
