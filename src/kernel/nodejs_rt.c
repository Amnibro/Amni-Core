#include <string.h>
#include "amni_core/nodejs_rt.h"
static void amni_nodert_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_nodert_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_nodert_init(amni_nodert_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_nodert_find_mod(const amni_nodert_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_NODERT_MOD_MAX;i++)if(ctx->mods[i].in_use&&amni_nodert_eq(ctx->mods[i].name,name))return (int)i;
    return -1;
}
int amni_nodert_require(amni_nodert_ctx_t* ctx, const char* mod){
    if(!ctx||!mod||!mod[0])return 0;
    if(amni_nodert_find_mod(ctx,mod)>=0){ctx->rejected_dup_mod++;return 0;}
    for(uint32_t i=0;i<AMNI_NODERT_MOD_MAX;i++){
        if(!ctx->mods[i].in_use){
            ctx->mods[i].in_use=1u;
            amni_nodert_cpy(ctx->mods[i].name,mod,AMNI_NODERT_NAME_MAX);
            ctx->requires++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_nodert_spawn(amni_nodert_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_NODERT_WORKER_MAX;i++){
        if(!ctx->workers[i].in_use){
            amni_nodert_worker_t* w=&ctx->workers[i];
            memset(w,0,sizeof(*w));
            w->in_use=1u;w->running=1u;w->id=ctx->next_id++;
            ctx->spawns++;
            return w->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_nodert_worker_t* amni_nodert_find_worker(amni_nodert_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_NODERT_WORKER_MAX;i++)if(ctx->workers[i].in_use&&ctx->workers[i].id==id)return &ctx->workers[i];
    return 0;
}
int amni_nodert_task(amni_nodert_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_nodert_worker_t* w=amni_nodert_find_worker(ctx,id);
    if(!w){ctx->rejected_unknown++;return 0;}
    if(!w->running){ctx->rejected_not_running++;return 0;}
    w->tasks++;ctx->tasks++;return 1;
}
int amni_nodert_terminate(amni_nodert_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    amni_nodert_worker_t* w=amni_nodert_find_worker(ctx,id);
    if(!w){ctx->rejected_unknown++;return 0;}
    if(!w->running){ctx->rejected_not_running++;return 0;}
    w->running=0u;w->in_use=0u;ctx->terminates++;return 1;
}
