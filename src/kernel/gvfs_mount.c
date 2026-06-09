#include <string.h>
#include "amni_core/gvfs_mount.h"
static int amni_gvfs_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_gvfs_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_gvfs_init(amni_gvfs_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static int amni_gvfs_scheme_valid(uint32_t s){
    return s>=AMNI_GVFS_SCHEME_SMB&&s<=AMNI_GVFS_SCHEME_RECENT;
}
static amni_gvfs_mount_t* amni_gvfs_find(amni_gvfs_ctx_t* ctx, const char* uri){
    if(!ctx||!uri)return 0;
    for(uint32_t i=0;i<AMNI_GVFS_MAX;i++)if(ctx->mounts[i].in_use&&amni_gvfs_streq(ctx->mounts[i].uri,uri))return &ctx->mounts[i];
    return 0;
}
int amni_gvfs_add(amni_gvfs_ctx_t* ctx, const char* uri, const char* label, uint32_t scheme){
    if(!ctx||!uri||!label||!uri[0])return 0;
    if(!amni_gvfs_scheme_valid(scheme)){ctx->rejected_bad_scheme++;return 0;}
    if(amni_gvfs_find(ctx,uri)){ctx->rejected_dup_uri++;return 0;}
    for(uint32_t i=0;i<AMNI_GVFS_MAX;i++){
        if(!ctx->mounts[i].in_use){
            amni_gvfs_mount_t* m=&ctx->mounts[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;
            m->scheme=scheme;
            amni_gvfs_strcpy(m->uri,uri,AMNI_GVFS_URI_MAX);
            amni_gvfs_strcpy(m->label,label,AMNI_GVFS_LABEL_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_gvfs_remove(amni_gvfs_ctx_t* ctx, const char* uri){
    amni_gvfs_mount_t* m=amni_gvfs_find(ctx,uri);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(m,0,sizeof(*m));
    ctx->removes++;
    return 1;
}
int amni_gvfs_mount(amni_gvfs_ctx_t* ctx, const char* uri){
    amni_gvfs_mount_t* m=amni_gvfs_find(ctx,uri);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    if(m->mounted){ctx->rejected_already_mounted++;return 0;}
    m->mounted=1u;
    ctx->mounts_ok++;
    return 1;
}
int amni_gvfs_unmount(amni_gvfs_ctx_t* ctx, const char* uri){
    amni_gvfs_mount_t* m=amni_gvfs_find(ctx,uri);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!m->mounted){ctx->rejected_not_mounted++;return 0;}
    m->mounted=0u;
    ctx->unmounts++;
    return 1;
}
uint32_t amni_gvfs_count(const amni_gvfs_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GVFS_MAX;i++)if(ctx->mounts[i].in_use)n++;
    return n;
}
uint32_t amni_gvfs_mounted_count(const amni_gvfs_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GVFS_MAX;i++)if(ctx->mounts[i].in_use&&ctx->mounts[i].mounted)n++;
    return n;
}
