#include <string.h>
#include "amni_core/tekton.h"
static void amni_tkn_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_tkn_init(amni_tkn_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_tkn_find_pr(const amni_tkn_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_TKN_PR_MAX;i++)if(ctx->prs[i].in_use&&ctx->prs[i].id==id)return (int)i;
    return -1;
}
static amni_tkn_tr_t* amni_tkn_find_tr(amni_tkn_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_TKN_TR_MAX;i++)if(ctx->trs[i].in_use&&ctx->trs[i].id==id)return &ctx->trs[i];
    return 0;
}
uint32_t amni_tkn_pipeline_run(amni_tkn_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_TKN_PR_MAX;i++){
        if(!ctx->prs[i].in_use){
            amni_tkn_pr_t* p=&ctx->prs[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->id=ctx->next_id++;
            amni_tkn_cpy(p->name,name,AMNI_TKN_NAME_MAX);
            ctx->pr_creates++;
            return p->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_tkn_task_run(amni_tkn_ctx_t* ctx, uint32_t pr_id, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    int pi=amni_tkn_find_pr(ctx,pr_id);
    if(pi<0){ctx->rejected_no_pr++;return 0u;}
    for(uint32_t i=0;i<AMNI_TKN_TR_MAX;i++){
        if(!ctx->trs[i].in_use){
            amni_tkn_tr_t* t=&ctx->trs[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->id=ctx->next_id++;t->pr_idx=(uint32_t)pi;t->status=AMNI_TKN_ST_CREATED;
            amni_tkn_cpy(t->name,name,AMNI_TKN_NAME_MAX);
            ctx->prs[pi].tr_count++;
            ctx->tr_creates++;
            return t->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_tkn_start(amni_tkn_ctx_t* ctx, uint32_t tr_id){
    if(!ctx||tr_id==0u)return 0;
    amni_tkn_tr_t* t=amni_tkn_find_tr(ctx,tr_id);
    if(!t){ctx->rejected_unknown_tr++;return 0;}
    if(t->status!=AMNI_TKN_ST_CREATED){ctx->rejected_bad_status++;return 0;}
    t->status=AMNI_TKN_ST_RUNNING;ctx->starts++;return 1;
}
int amni_tkn_finish(amni_tkn_ctx_t* ctx, uint32_t tr_id, uint32_t ok){
    if(!ctx||tr_id==0u)return 0;
    amni_tkn_tr_t* t=amni_tkn_find_tr(ctx,tr_id);
    if(!t){ctx->rejected_unknown_tr++;return 0;}
    if(t->status!=AMNI_TKN_ST_RUNNING){ctx->rejected_bad_status++;return 0;}
    t->status=ok?AMNI_TKN_ST_SUCCEEDED:AMNI_TKN_ST_FAILED;
    if(ok)ctx->successes++;else ctx->failures++;
    return 1;
}
