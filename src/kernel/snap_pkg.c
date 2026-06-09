#include <string.h>
#include "amni_core/snap_pkg.h"
static int amni_snap_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_snap_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_snap_init(amni_snap_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_snap_pkg_t* amni_snap_find(amni_snap_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_SNAP_MAX;i++)if(ctx->pkgs[i].in_use&&amni_snap_streq(ctx->pkgs[i].name,name))return &ctx->pkgs[i];
    return 0;
}
int amni_snap_install(amni_snap_ctx_t* ctx, const char* name, const char* version, uint32_t confinement, uint32_t channel){
    if(!ctx||!name||!version||!name[0])return 0;
    if(confinement>AMNI_SNAP_CONF_DEVMODE){ctx->rejected_bad_confinement++;return 0;}
    if(channel>AMNI_SNAP_CHAN_EDGE){ctx->rejected_bad_channel++;return 0;}
    if(amni_snap_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_SNAP_MAX;i++){
        if(!ctx->pkgs[i].in_use){
            amni_snap_pkg_t* p=&ctx->pkgs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;
            p->confinement=confinement;
            p->channel=channel;
            p->revision=1u;
            amni_snap_strcpy(p->name,name,AMNI_SNAP_NAME_MAX);
            amni_snap_strcpy(p->version,version,AMNI_SNAP_VER_MAX);
            ctx->installs++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_snap_remove(amni_snap_ctx_t* ctx, const char* name){
    amni_snap_pkg_t* p=amni_snap_find(ctx,name);
    if(!p){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(p,0,sizeof(*p));
    ctx->removes++;
    return 1;
}
int amni_snap_refresh(amni_snap_ctx_t* ctx, const char* name, const char* new_version){
    amni_snap_pkg_t* p=amni_snap_find(ctx,name);
    if(!p||!new_version){if(ctx)ctx->rejected_unknown++;return 0;}
    amni_snap_strcpy(p->version,new_version,AMNI_SNAP_VER_MAX);
    p->revision++;
    ctx->refreshes++;
    return 1;
}
uint32_t amni_snap_revision_of(const amni_snap_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0u;
    for(uint32_t i=0;i<AMNI_SNAP_MAX;i++)if(ctx->pkgs[i].in_use&&amni_snap_streq(ctx->pkgs[i].name,name))return ctx->pkgs[i].revision;
    return 0u;
}
uint32_t amni_snap_count(const amni_snap_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SNAP_MAX;i++)if(ctx->pkgs[i].in_use)n++;
    return n;
}
