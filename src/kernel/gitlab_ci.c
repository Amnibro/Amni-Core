#include <string.h>
#include "amni_core/gitlab_ci.h"
static void amni_glci_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_glci_init(amni_glci_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_glci_find_pipe(const amni_glci_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_GLCI_PIPE_MAX;i++)if(ctx->pipes[i].in_use&&ctx->pipes[i].id==id)return (int)i;
    return -1;
}
static amni_glci_job_t* amni_glci_find_job(amni_glci_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_GLCI_JOB_MAX;i++)if(ctx->jobs[i].in_use&&ctx->jobs[i].id==id)return &ctx->jobs[i];
    return 0;
}
uint32_t amni_glci_pipeline(amni_glci_ctx_t* ctx, const char* ref){
    if(!ctx||!ref||!ref[0])return 0u;
    for(uint32_t i=0;i<AMNI_GLCI_PIPE_MAX;i++){
        if(!ctx->pipes[i].in_use){
            amni_glci_pipe_t* p=&ctx->pipes[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->id=ctx->next_id++;
            amni_glci_cpy(p->ref,ref,AMNI_GLCI_NAME_MAX);
            ctx->pipe_creates++;
            return p->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_glci_add_job(amni_glci_ctx_t* ctx, uint32_t pipe_id, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    int pi=amni_glci_find_pipe(ctx,pipe_id);
    if(pi<0){ctx->rejected_no_pipe++;return 0u;}
    for(uint32_t i=0;i<AMNI_GLCI_JOB_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_glci_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->id=ctx->next_id++;j->pipe_idx=(uint32_t)pi;j->status=AMNI_GLCI_ST_PENDING;
            amni_glci_cpy(j->name,name,AMNI_GLCI_NAME_MAX);
            ctx->pipes[pi].job_count++;
            ctx->job_adds++;
            return j->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_glci_run(amni_glci_ctx_t* ctx, uint32_t job_id){
    if(!ctx||job_id==0u)return 0;
    amni_glci_job_t* j=amni_glci_find_job(ctx,job_id);
    if(!j){ctx->rejected_unknown_job++;return 0;}
    if(j->status!=AMNI_GLCI_ST_PENDING){ctx->rejected_bad_status++;return 0;}
    j->status=AMNI_GLCI_ST_RUNNING;ctx->runs++;return 1;
}
int amni_glci_finish(amni_glci_ctx_t* ctx, uint32_t job_id, uint32_t ok){
    if(!ctx||job_id==0u)return 0;
    amni_glci_job_t* j=amni_glci_find_job(ctx,job_id);
    if(!j){ctx->rejected_unknown_job++;return 0;}
    if(j->status!=AMNI_GLCI_ST_RUNNING){ctx->rejected_bad_status++;return 0;}
    j->status=ok?AMNI_GLCI_ST_PASSED:AMNI_GLCI_ST_FAILED;
    if(ok)ctx->passes++;else ctx->fails++;
    return 1;
}
