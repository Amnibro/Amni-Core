#include <string.h>
#include "amni_core/meson.h"
static void amni_meson_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_meson_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_meson_init(amni_meson_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_meson_find_proj(const amni_meson_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_MESON_PROJ_MAX;i++)if(ctx->projs[i].in_use&&amni_meson_eq(ctx->projs[i].name,name))return (int)i;
    return -1;
}
static int amni_meson_find_tgt(const amni_meson_ctx_t* ctx, uint32_t pi, const char* tgt){
    for(uint32_t i=0;i<AMNI_MESON_TGT_MAX;i++)if(ctx->targets[i].in_use&&ctx->targets[i].proj_idx==pi&&amni_meson_eq(ctx->targets[i].name,tgt))return (int)i;
    return -1;
}
int amni_meson_setup(amni_meson_ctx_t* ctx, const char* proj){
    if(!ctx||!proj||!proj[0])return 0;
    if(amni_meson_find_proj(ctx,proj)>=0){ctx->rejected_dup_proj++;return 0;}
    for(uint32_t i=0;i<AMNI_MESON_PROJ_MAX;i++){
        if(!ctx->projs[i].in_use){
            amni_meson_proj_t* p=&ctx->projs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->setup=1u;
            amni_meson_cpy(p->name,proj,AMNI_MESON_NAME_MAX);
            ctx->setups++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_meson_add_target(amni_meson_ctx_t* ctx, const char* proj, const char* tgt){
    if(!ctx||!proj||!tgt||!tgt[0])return 0;
    int pi=amni_meson_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    if(!ctx->projs[pi].setup){ctx->rejected_not_setup++;return 0;}
    for(uint32_t i=0;i<AMNI_MESON_TGT_MAX;i++){
        if(!ctx->targets[i].in_use){
            amni_meson_tgt_t* t=&ctx->targets[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->proj_idx=(uint32_t)pi;
            amni_meson_cpy(t->name,tgt,AMNI_MESON_NAME_MAX);
            ctx->tgt_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_meson_compile(amni_meson_ctx_t* ctx, const char* proj, const char* tgt){
    if(!ctx||!proj||!tgt)return 0;
    int pi=amni_meson_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    int ti=amni_meson_find_tgt(ctx,(uint32_t)pi,tgt);
    if(ti<0){ctx->rejected_no_tgt++;return 0;}
    ctx->targets[ti].compiled=1u;ctx->compiles++;return 1;
}
int amni_meson_install(amni_meson_ctx_t* ctx, const char* proj, const char* tgt){
    if(!ctx||!proj||!tgt)return 0;
    int pi=amni_meson_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    int ti=amni_meson_find_tgt(ctx,(uint32_t)pi,tgt);
    if(ti<0){ctx->rejected_no_tgt++;return 0;}
    if(!ctx->targets[ti].compiled){ctx->rejected_not_compiled++;return 0;}
    ctx->targets[ti].installed=1u;ctx->installs++;return 1;
}
