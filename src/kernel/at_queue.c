#include <string.h>
#include "amni_core/at_queue.h"
static void amni_at_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_at_init(amni_at_ctx_t* ctx, uint64_t now_secs){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
    ctx->now_secs=now_secs;
}
uint32_t amni_at_enqueue(amni_at_ctx_t* ctx, const char* cmd, uint64_t run_at){
    if(!ctx||!cmd||!cmd[0])return 0u;
    if(run_at<ctx->now_secs){ctx->rejected_in_past++;return 0u;}
    for(uint32_t i=0;i<AMNI_AT_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_at_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->job_id=ctx->next_id++;j->run_at=run_at;
            amni_at_strcpy(j->cmd,cmd,AMNI_AT_CMD_MAX);
            ctx->enqueues++;
            return j->job_id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_at_cancel(amni_at_ctx_t* ctx, uint32_t job_id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_AT_MAX;i++){
        if(ctx->jobs[i].in_use&&ctx->jobs[i].job_id==job_id){
            memset(&ctx->jobs[i],0,sizeof(amni_at_job_t));
            ctx->cancels++;
            return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
uint32_t amni_at_tick(amni_at_ctx_t* ctx, uint64_t now_secs){
    if(!ctx)return 0u;
    ctx->now_secs=now_secs;
    uint32_t fired=0u;
    for(uint32_t i=0;i<AMNI_AT_MAX;i++){
        amni_at_job_t* j=&ctx->jobs[i];
        if(j->in_use&&!j->fired&&j->run_at<=now_secs){
            j->fired=1u;
            ctx->fires++;
            fired++;
        }
    }
    return fired;
}
uint32_t amni_at_pending_count(const amni_at_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_AT_MAX;i++)if(ctx->jobs[i].in_use&&!ctx->jobs[i].fired)n++;
    return n;
}
