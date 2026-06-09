#include <string.h>
#include "amni_core/cmake.h"
static void amni_cmake_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_cmake_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_cmake_init(amni_cmake_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_cmake_find_proj(const amni_cmake_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_CMAKE_PROJ_MAX;i++)if(ctx->projs[i].in_use&&amni_cmake_eq(ctx->projs[i].name,name))return (int)i;
    return -1;
}
int amni_cmake_configure(amni_cmake_ctx_t* ctx, const char* proj){
    if(!ctx||!proj||!proj[0])return 0;
    int pi=amni_cmake_find_proj(ctx,proj);
    if(pi>=0){ctx->rejected_dup_proj++;return 0;}
    for(uint32_t i=0;i<AMNI_CMAKE_PROJ_MAX;i++){
        if(!ctx->projs[i].in_use){
            amni_cmake_proj_t* p=&ctx->projs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->configured=1u;
            amni_cmake_cpy(p->name,proj,AMNI_CMAKE_NAME_MAX);
            ctx->configures++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_cmake_generate(amni_cmake_ctx_t* ctx, const char* proj){
    if(!ctx||!proj)return 0;
    int pi=amni_cmake_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    if(!ctx->projs[pi].configured){ctx->rejected_not_configured++;return 0;}
    ctx->projs[pi].generated=1u;ctx->generates++;return 1;
}
int amni_cmake_add_target(amni_cmake_ctx_t* ctx, const char* proj, const char* tgt){
    if(!ctx||!proj||!tgt)return 0;
    int pi=amni_cmake_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    if(!ctx->projs[pi].generated){ctx->rejected_not_generated++;return 0;}
    for(uint32_t i=0;i<AMNI_CMAKE_TGT_MAX;i++){
        if(!ctx->targets[i].in_use){
            amni_cmake_tgt_t* t=&ctx->targets[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->proj_idx=(uint32_t)pi;
            amni_cmake_cpy(t->name,tgt,AMNI_CMAKE_NAME_MAX);
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_cmake_build(amni_cmake_ctx_t* ctx, const char* proj, const char* tgt){
    if(!ctx||!proj||!tgt)return 0;
    int pi=amni_cmake_find_proj(ctx,proj);
    if(pi<0){ctx->rejected_no_proj++;return 0;}
    for(uint32_t i=0;i<AMNI_CMAKE_TGT_MAX;i++){
        if(ctx->targets[i].in_use&&ctx->targets[i].proj_idx==(uint32_t)pi&&amni_cmake_eq(ctx->targets[i].name,tgt)){
            ctx->targets[i].builds++;ctx->builds++;return 1;
        }
    }
    return 0;
}
