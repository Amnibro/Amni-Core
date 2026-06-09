#include <string.h>
#include "amni_core/anacron.h"
static int amni_anacron_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_anacron_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_anacron_init(amni_anacron_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_anacron_job_t* amni_anacron_find(amni_anacron_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_ANACRON_MAX;i++)if(ctx->jobs[i].in_use&&amni_anacron_streq(ctx->jobs[i].name,name))return &ctx->jobs[i];
    return 0;
}
int amni_anacron_register(amni_anacron_ctx_t* ctx, const char* name, uint32_t period_days, const char* cmd){
    if(!ctx||!name||!cmd||!name[0]||!cmd[0])return 0;
    if(period_days==0u){ctx->rejected_zero_period++;return 0;}
    if(amni_anacron_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_ANACRON_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_anacron_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->period_days=period_days;
            amni_anacron_strcpy(j->name,name,AMNI_ANACRON_NAME_MAX);
            amni_anacron_strcpy(j->cmd,cmd,AMNI_ANACRON_CMD_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_anacron_run(amni_anacron_ctx_t* ctx, uint32_t now_day){
    if(!ctx)return 0u;
    uint32_t ran=0u;
    for(uint32_t i=0;i<AMNI_ANACRON_MAX;i++){
        amni_anacron_job_t* j=&ctx->jobs[i];
        if(!j->in_use)continue;
        uint32_t due=j->has_run?(j->last_run_day+j->period_days):0u;
        if(!j->has_run||now_day>=due){
            j->last_run_day=now_day;j->has_run=1u;
            ctx->runs++;ran++;
        }
    }
    return ran;
}
int amni_anacron_last_run(const amni_anacron_ctx_t* ctx, const char* name, uint32_t* out_day){
    if(!ctx||!name||!out_day)return 0;
    for(uint32_t i=0;i<AMNI_ANACRON_MAX;i++)if(ctx->jobs[i].in_use&&amni_anacron_streq(ctx->jobs[i].name,name)){
        if(!ctx->jobs[i].has_run)return 0;
        *out_day=ctx->jobs[i].last_run_day;return 1;
    }
    return 0;
}
uint32_t amni_anacron_count(const amni_anacron_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_ANACRON_MAX;i++)if(ctx->jobs[i].in_use)n++;
    return n;
}
