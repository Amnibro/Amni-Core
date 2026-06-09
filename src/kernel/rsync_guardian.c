#include <string.h>
#include "amni_core/rsync_guardian.h"
static void amni_rsyncd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_rsyncd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_rsyncd_init(amni_rsyncd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_rsyncd_mod_t* amni_rsyncd_find(amni_rsyncd_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_RSYNCD_MAX;i++)if(ctx->mods[i].in_use&&amni_rsyncd_eq(ctx->mods[i].name,name))return &ctx->mods[i];
    return 0;
}
int amni_rsyncd_add(amni_rsyncd_ctx_t* ctx, const char* name, const char* path, const char* auth_users, uint32_t read_only){
    if(!ctx||!name||!path||!auth_users||!name[0]||!path[0])return 0;
    if(amni_rsyncd_find(ctx,name)){ctx->rejected_dup_module++;return 0;}
    for(uint32_t i=0;i<AMNI_RSYNCD_MAX;i++){
        if(!ctx->mods[i].in_use){
            amni_rsyncd_mod_t* m=&ctx->mods[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->read_only=read_only?1u:0u;
            amni_rsyncd_cpy(m->name,name,AMNI_RSYNCD_NAME_MAX);
            amni_rsyncd_cpy(m->path,path,AMNI_RSYNCD_PATH_MAX);
            amni_rsyncd_cpy(m->auth_users,auth_users,AMNI_RSYNCD_USERS_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_rsyncd_pull(amni_rsyncd_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_rsyncd_mod_t* m=amni_rsyncd_find(ctx,name);
    if(!m){ctx->rejected_unknown++;return 0;}
    m->pulls++;ctx->pulls_total++;return 1;
}
int amni_rsyncd_push(amni_rsyncd_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_rsyncd_mod_t* m=amni_rsyncd_find(ctx,name);
    if(!m){ctx->rejected_unknown++;return 0;}
    if(m->read_only){ctx->rejected_readonly_write++;return 0;}
    m->pushes++;ctx->pushes_total++;return 1;
}
uint32_t amni_rsyncd_count(const amni_rsyncd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_RSYNCD_MAX;i++)if(ctx->mods[i].in_use)n++;
    return n;
}
