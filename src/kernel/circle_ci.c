#include <string.h>
#include "amni_core/circle_ci.h"
static void amni_circle_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_circle_init(amni_circle_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_circle_find_wf(const amni_circle_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_CIRCLE_WF_MAX;i++)if(ctx->wfs[i].in_use&&ctx->wfs[i].id==id)return (int)i;
    return -1;
}
static amni_circle_job_t* amni_circle_find_job(amni_circle_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_CIRCLE_JOB_MAX;i++)if(ctx->jobs[i].in_use&&ctx->jobs[i].id==id)return &ctx->jobs[i];
    return 0;
}
uint32_t amni_circle_workflow(amni_circle_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_CIRCLE_WF_MAX;i++){
        if(!ctx->wfs[i].in_use){
            amni_circle_wf_t* w=&ctx->wfs[i];
            memset(w,0,sizeof(*w));
            w->in_use=1u;w->id=ctx->next_id++;
            amni_circle_cpy(w->name,name,AMNI_CIRCLE_NAME_MAX);
            ctx->wf_creates++;
            return w->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_circle_job(amni_circle_ctx_t* ctx, uint32_t wf_id, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    int wi=amni_circle_find_wf(ctx,wf_id);
    if(wi<0){ctx->rejected_no_wf++;return 0u;}
    for(uint32_t i=0;i<AMNI_CIRCLE_JOB_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_circle_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->id=ctx->next_id++;j->wf_idx=(uint32_t)wi;j->status=AMNI_CIRCLE_ST_QUEUED;
            amni_circle_cpy(j->name,name,AMNI_CIRCLE_NAME_MAX);
            ctx->wfs[wi].job_count++;
            ctx->job_adds++;
            return j->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_circle_start(amni_circle_ctx_t* ctx, uint32_t job_id){
    if(!ctx||job_id==0u)return 0;
    amni_circle_job_t* j=amni_circle_find_job(ctx,job_id);
    if(!j){ctx->rejected_unknown_job++;return 0;}
    if(j->status!=AMNI_CIRCLE_ST_QUEUED){ctx->rejected_bad_status++;return 0;}
    j->status=AMNI_CIRCLE_ST_RUNNING;ctx->starts++;return 1;
}
int amni_circle_finish(amni_circle_ctx_t* ctx, uint32_t job_id, uint32_t ok){
    if(!ctx||job_id==0u)return 0;
    amni_circle_job_t* j=amni_circle_find_job(ctx,job_id);
    if(!j){ctx->rejected_unknown_job++;return 0;}
    if(j->status!=AMNI_CIRCLE_ST_RUNNING){ctx->rejected_bad_status++;return 0;}
    j->status=AMNI_CIRCLE_ST_DONE;j->ok=ok?1u:0u;
    if(ok)ctx->successes++;else ctx->failures++;
    return 1;
}
