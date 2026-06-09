#include <string.h>
#include "amni_core/jenkins.h"
static void amni_jenkins_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_jenkins_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_jenkins_init(amni_jenkins_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_jenkins_find_job(const amni_jenkins_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_JENKINS_JOB_MAX;i++)if(ctx->jobs[i].in_use&&amni_jenkins_eq(ctx->jobs[i].name,name))return (int)i;
    return -1;
}
static amni_jenkins_build_t* amni_jenkins_find_build(amni_jenkins_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_JENKINS_BUILD_MAX;i++)if(ctx->builds[i].in_use&&ctx->builds[i].id==id)return &ctx->builds[i];
    return 0;
}
int amni_jenkins_add_job(amni_jenkins_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_jenkins_find_job(ctx,name)>=0){ctx->rejected_dup_job++;return 0;}
    for(uint32_t i=0;i<AMNI_JENKINS_JOB_MAX;i++){
        if(!ctx->jobs[i].in_use){
            ctx->jobs[i].in_use=1u;
            amni_jenkins_cpy(ctx->jobs[i].name,name,AMNI_JENKINS_NAME_MAX);
            ctx->job_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_jenkins_trigger(amni_jenkins_ctx_t* ctx, const char* job){
    if(!ctx||!job)return 0u;
    int ji=amni_jenkins_find_job(ctx,job);
    if(ji<0){ctx->rejected_no_job++;return 0u;}
    for(uint32_t i=0;i<AMNI_JENKINS_BUILD_MAX;i++){
        if(!ctx->builds[i].in_use){
            amni_jenkins_build_t* b=&ctx->builds[i];
            memset(b,0,sizeof(*b));
            b->in_use=1u;b->id=ctx->next_id++;b->job_idx=(uint32_t)ji;b->status=AMNI_JENKINS_ST_QUEUED;
            ctx->triggers++;
            return b->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_jenkins_start(amni_jenkins_ctx_t* ctx, uint32_t build_id){
    if(!ctx||build_id==0u)return 0;
    amni_jenkins_build_t* b=amni_jenkins_find_build(ctx,build_id);
    if(!b){ctx->rejected_unknown_build++;return 0;}
    if(b->status!=AMNI_JENKINS_ST_QUEUED){ctx->rejected_bad_status++;return 0;}
    b->status=AMNI_JENKINS_ST_RUNNING;ctx->starts++;return 1;
}
int amni_jenkins_complete(amni_jenkins_ctx_t* ctx, uint32_t build_id, uint32_t ok){
    if(!ctx||build_id==0u)return 0;
    amni_jenkins_build_t* b=amni_jenkins_find_build(ctx,build_id);
    if(!b){ctx->rejected_unknown_build++;return 0;}
    if(b->status!=AMNI_JENKINS_ST_RUNNING){ctx->rejected_bad_status++;return 0;}
    b->status=ok?AMNI_JENKINS_ST_SUCCESS:AMNI_JENKINS_ST_FAILED;
    if(ok)ctx->successes++;else ctx->failures++;
    return 1;
}
