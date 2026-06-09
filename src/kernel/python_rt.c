#include <string.h>
#include "amni_core/python_rt.h"
static void amni_pyrt_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_pyrt_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_pyrt_init(amni_pyrt_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_pyrt_find_mod(const amni_pyrt_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_PYRT_MOD_MAX;i++)if(ctx->mods[i].in_use&&amni_pyrt_eq(ctx->mods[i].name,name))return (int)i;
    return -1;
}
int amni_pyrt_import(amni_pyrt_ctx_t* ctx, const char* mod){
    if(!ctx||!mod||!mod[0])return 0;
    if(amni_pyrt_find_mod(ctx,mod)>=0){ctx->rejected_dup_mod++;return 0;}
    for(uint32_t i=0;i<AMNI_PYRT_MOD_MAX;i++){
        if(!ctx->mods[i].in_use){
            ctx->mods[i].in_use=1u;
            amni_pyrt_cpy(ctx->mods[i].name,mod,AMNI_PYRT_NAME_MAX);
            ctx->imports++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_pyrt_start(amni_pyrt_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_PYRT_INTERP_MAX;i++){
        if(!ctx->interps[i].in_use){
            amni_pyrt_interp_t* p=&ctx->interps[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->running=1u;p->id=ctx->next_id++;
            ctx->starts++;
            return p->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_pyrt_interp_t* amni_pyrt_find_interp(amni_pyrt_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_PYRT_INTERP_MAX;i++)if(ctx->interps[i].in_use&&ctx->interps[i].id==id)return &ctx->interps[i];
    return 0;
}
int amni_pyrt_exec(amni_pyrt_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_pyrt_interp_t* p=amni_pyrt_find_interp(ctx,id);
    if(!p){ctx->rejected_unknown++;return 0;}
    if(!p->running){ctx->rejected_not_running++;return 0;}
    p->execs++;ctx->execs++;return 1;
}
int amni_pyrt_stop(amni_pyrt_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_pyrt_interp_t* p=amni_pyrt_find_interp(ctx,id);
    if(!p){ctx->rejected_unknown++;return 0;}
    if(!p->running){ctx->rejected_not_running++;return 0;}
    p->running=0u;p->in_use=0u;ctx->stops++;return 1;
}
