#include <string.h>
#include "amni_core/buildbot.h"
static void amni_bb_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_bb_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_bb_init(amni_bb_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_bb_find_builder(const amni_bb_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_BB_BUILDER_MAX;i++)if(ctx->builders[i].in_use&&amni_bb_eq(ctx->builders[i].name,name))return (int)i;
    return -1;
}
int amni_bb_add_builder(amni_bb_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_bb_find_builder(ctx,name)>=0){ctx->rejected_dup_builder++;return 0;}
    for(uint32_t i=0;i<AMNI_BB_BUILDER_MAX;i++){
        if(!ctx->builders[i].in_use){
            ctx->builders[i].in_use=1u;
            amni_bb_cpy(ctx->builders[i].name,name,AMNI_BB_NAME_MAX);
            ctx->builder_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_bb_worker_join(amni_bb_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_BB_WORKER_MAX;i++){
        if(!ctx->workers[i].in_use){
            ctx->workers[i].in_use=1u;ctx->workers[i].busy=0u;ctx->workers[i].id=ctx->next_id++;
            ctx->worker_joins++;
            return ctx->workers[i].id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static int amni_bb_pick_worker(amni_bb_ctx_t* ctx){
    for(uint32_t i=0;i<AMNI_BB_WORKER_MAX;i++)if(ctx->workers[i].in_use&&!ctx->workers[i].busy)return (int)i;
    return -1;
}
uint32_t amni_bb_dispatch(amni_bb_ctx_t* ctx, const char* builder){
    if(!ctx||!builder)return 0u;
    int bi=amni_bb_find_builder(ctx,builder);
    if(bi<0){ctx->rejected_no_builder++;return 0u;}
    int wi=amni_bb_pick_worker(ctx);
    if(wi<0){ctx->rejected_no_worker++;return 0u;}
    for(uint32_t i=0;i<AMNI_BB_BUILD_MAX;i++){
        if(!ctx->builds[i].in_use){
            amni_bb_build_t* b=&ctx->builds[i];
            memset(b,0,sizeof(*b));
            b->in_use=1u;b->id=ctx->next_id++;b->builder_idx=(uint32_t)bi;b->worker_id=ctx->workers[wi].id;
            ctx->workers[wi].busy=1u;
            ctx->dispatches++;
            return b->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_bb_complete(amni_bb_ctx_t* ctx, uint32_t build_id, uint32_t ok){
    if(!ctx||build_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_BB_BUILD_MAX;i++){
        if(ctx->builds[i].in_use&&ctx->builds[i].id==build_id){
            if(ctx->builds[i].done){ctx->rejected_already_done++;return 0;}
            ctx->builds[i].done=1u;ctx->builds[i].ok=ok?1u:0u;
            for(uint32_t k=0;k<AMNI_BB_WORKER_MAX;k++)if(ctx->workers[k].in_use&&ctx->workers[k].id==ctx->builds[i].worker_id)ctx->workers[k].busy=0u;
            if(ok)ctx->successes++;else ctx->failures++;
            return 1;
        }
    }
    ctx->rejected_unknown_build++;
    return 0;
}
