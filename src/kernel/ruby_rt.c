#include <string.h>
#include "amni_core/ruby_rt.h"
static void amni_rbrt_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_rbrt_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_rbrt_init(amni_rbrt_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_rbrt_find_gem(const amni_rbrt_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_RBRT_GEM_MAX;i++)if(ctx->gems[i].in_use&&amni_rbrt_eq(ctx->gems[i].name,name))return (int)i;
    return -1;
}
int amni_rbrt_load_gem(amni_rbrt_ctx_t* ctx, const char* gem){
    if(!ctx||!gem||!gem[0])return 0;
    if(amni_rbrt_find_gem(ctx,gem)>=0){ctx->rejected_dup_gem++;return 0;}
    for(uint32_t i=0;i<AMNI_RBRT_GEM_MAX;i++){
        if(!ctx->gems[i].in_use){
            ctx->gems[i].in_use=1u;
            amni_rbrt_cpy(ctx->gems[i].name,gem,AMNI_RBRT_NAME_MAX);
            ctx->gem_loads++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_rbrt_spawn(amni_rbrt_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_RBRT_FIBER_MAX;i++){
        if(!ctx->fibers[i].in_use){
            amni_rbrt_fiber_t* f=&ctx->fibers[i];
            memset(f,0,sizeof(*f));
            f->in_use=1u;f->alive=1u;f->id=ctx->next_id++;
            ctx->spawns++;
            return f->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_rbrt_fiber_t* amni_rbrt_find_fiber(amni_rbrt_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_RBRT_FIBER_MAX;i++)if(ctx->fibers[i].in_use&&ctx->fibers[i].id==id)return &ctx->fibers[i];
    return 0;
}
int amni_rbrt_resume(amni_rbrt_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_rbrt_fiber_t* f=amni_rbrt_find_fiber(ctx,id);
    if(!f){ctx->rejected_unknown++;return 0;}
    if(!f->alive){ctx->rejected_dead++;return 0;}
    f->resumes++;ctx->resumes++;return 1;
}
int amni_rbrt_terminate(amni_rbrt_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_rbrt_fiber_t* f=amni_rbrt_find_fiber(ctx,id);
    if(!f){ctx->rejected_unknown++;return 0;}
    if(!f->alive){ctx->rejected_dead++;return 0;}
    f->alive=0u;f->in_use=0u;ctx->terminates++;return 1;
}
