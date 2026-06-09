#include <string.h>
#include "amni_core/flatpak.h"
static int amni_flatpak_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_flatpak_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_flatpak_init(amni_flatpak_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_flatpak_app_t* amni_flatpak_find(amni_flatpak_ctx_t* ctx, const char* app_id){
    if(!ctx||!app_id)return 0;
    for(uint32_t i=0;i<AMNI_FLATPAK_MAX;i++)if(ctx->apps[i].in_use&&amni_flatpak_streq(ctx->apps[i].app_id,app_id))return &ctx->apps[i];
    return 0;
}
int amni_flatpak_install(amni_flatpak_ctx_t* ctx, const char* app_id, const char* runtime){
    if(!ctx||!app_id||!runtime||!app_id[0])return 0;
    if(!runtime[0]){ctx->rejected_no_runtime++;return 0;}
    if(amni_flatpak_find(ctx,app_id)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_FLATPAK_MAX;i++){
        if(!ctx->apps[i].in_use){
            amni_flatpak_app_t* a=&ctx->apps[i];
            memset(a,0,sizeof(*a));
            a->in_use=1u;
            amni_flatpak_strcpy(a->app_id,app_id,AMNI_FLATPAK_APPID_MAX);
            amni_flatpak_strcpy(a->runtime,runtime,AMNI_FLATPAK_RUNTIME_MAX);
            ctx->installs++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_flatpak_uninstall(amni_flatpak_ctx_t* ctx, const char* app_id){
    amni_flatpak_app_t* a=amni_flatpak_find(ctx,app_id);
    if(!a){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(a,0,sizeof(*a));
    ctx->uninstalls++;
    return 1;
}
int amni_flatpak_grant(amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm){
    amni_flatpak_app_t* a=amni_flatpak_find(ctx,app_id);
    if(!a){if(ctx)ctx->rejected_unknown++;return 0;}
    a->permissions|=perm;
    ctx->grants++;
    return 1;
}
int amni_flatpak_revoke(amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm){
    amni_flatpak_app_t* a=amni_flatpak_find(ctx,app_id);
    if(!a){if(ctx)ctx->rejected_unknown++;return 0;}
    a->permissions&=~perm;
    ctx->revokes++;
    return 1;
}
int amni_flatpak_has(const amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm){
    if(!ctx||!app_id)return 0;
    for(uint32_t i=0;i<AMNI_FLATPAK_MAX;i++)if(ctx->apps[i].in_use&&amni_flatpak_streq(ctx->apps[i].app_id,app_id))return (ctx->apps[i].permissions&perm)==perm?1:0;
    return 0;
}
uint32_t amni_flatpak_count(const amni_flatpak_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FLATPAK_MAX;i++)if(ctx->apps[i].in_use)n++;
    return n;
}
