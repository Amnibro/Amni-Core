#include <string.h>
#include "amni_core/color_mgmt.h"
static void amni_cm_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_cm_init(amni_cm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_profile_id=1u;
    ctx->next_display_id=1u;
}
uint32_t amni_cm_register_profile(amni_cm_ctx_t* ctx, const char* name, int32_t gamma_mcd, int32_t brightness_mcd, int32_t contrast_mcd){
    if(!ctx||!name||!name[0])return 0u;
    if(gamma_mcd<100||gamma_mcd>5000){ctx->rejected_gamma_range++;return 0u;}
    for(uint32_t i=0;i<AMNI_CM_PROFILES_MAX;i++){
        if(!ctx->profiles[i].in_use){
            amni_cm_profile_t* p=&ctx->profiles[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->id=ctx->next_profile_id++;
            amni_cm_strcpy(p->name,name,AMNI_CM_NAME_MAX);
            p->gamma_mcd=gamma_mcd;
            p->brightness_mcd=brightness_mcd;
            p->contrast_mcd=contrast_mcd;
            return p->id;
        }
    }
    return 0u;
}
uint32_t amni_cm_register_display(amni_cm_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_CM_DISPLAYS_MAX;i++){
        if(!ctx->displays[i].in_use){
            amni_cm_display_t* d=&ctx->displays[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            d->id=ctx->next_display_id++;
            return d->id;
        }
    }
    return 0u;
}
static amni_cm_profile_t* amni_cm_profile_find(amni_cm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CM_PROFILES_MAX;i++)if(ctx->profiles[i].in_use&&ctx->profiles[i].id==id)return &ctx->profiles[i];
    return 0;
}
static amni_cm_display_t* amni_cm_display_find(amni_cm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CM_DISPLAYS_MAX;i++)if(ctx->displays[i].in_use&&ctx->displays[i].id==id)return &ctx->displays[i];
    return 0;
}
int amni_cm_set_profile(amni_cm_ctx_t* ctx, uint32_t display_id, uint32_t profile_id){
    amni_cm_display_t* d=amni_cm_display_find(ctx,display_id);
    amni_cm_profile_t* p=amni_cm_profile_find(ctx,profile_id);
    if(!d||!p){if(ctx)ctx->rejected_unknown++;return 0;}
    d->active_profile_id=profile_id;
    ctx->applies++;
    return 1;
}
uint32_t amni_cm_active_profile(const amni_cm_ctx_t* ctx, uint32_t display_id){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_CM_DISPLAYS_MAX;i++)if(ctx->displays[i].in_use&&ctx->displays[i].id==display_id)return ctx->displays[i].active_profile_id;
    return 0u;
}
