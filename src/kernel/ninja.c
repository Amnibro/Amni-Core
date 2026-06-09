#include <string.h>
#include "amni_core/ninja.h"
static void amni_ninja_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_ninja_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_ninja_init(amni_ninja_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_ninja_find(const amni_ninja_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_NINJA_TGT_MAX;i++)if(ctx->targets[i].in_use&&amni_ninja_eq(ctx->targets[i].name,name))return (int)i;
    return -1;
}
int amni_ninja_add_target(amni_ninja_ctx_t* ctx, const char* name, const char* dep){
    if(!ctx||!name||!name[0])return 0;
    if(amni_ninja_find(ctx,name)>=0){ctx->rejected_dup_tgt++;return 0;}
    int di=dep&&dep[0]?amni_ninja_find(ctx,dep):-1;
    if(dep&&dep[0]&&di<0){ctx->rejected_no_dep++;return 0;}
    for(uint32_t i=0;i<AMNI_NINJA_TGT_MAX;i++){
        if(!ctx->targets[i].in_use){
            amni_ninja_tgt_t* t=&ctx->targets[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;
            amni_ninja_cpy(t->name,name,AMNI_NINJA_NAME_MAX);
            t->has_dep=(di>=0)?1u:0u;
            t->dep_idx=(di>=0)?(uint32_t)di:0u;
            ctx->target_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_ninja_build(amni_ninja_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int ti=amni_ninja_find(ctx,name);
    if(ti<0){ctx->rejected_no_tgt++;return 0;}
    amni_ninja_tgt_t* t=&ctx->targets[ti];
    if(t->has_dep&&!ctx->targets[t->dep_idx].built){ctx->rejected_dep_unbuilt++;return 0;}
    t->built=1u;t->build_count++;ctx->builds++;return 1;
}
int amni_ninja_clean(amni_ninja_ctx_t* ctx){
    if(!ctx)return 0;
    uint32_t cleaned=0u;
    for(uint32_t i=0;i<AMNI_NINJA_TGT_MAX;i++){
        if(ctx->targets[i].in_use&&ctx->targets[i].built){
            ctx->targets[i].built=0u;cleaned++;
        }
    }
    ctx->cleans++;return (int)cleaned;
}
