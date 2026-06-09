#include <string.h>
#include "amni_core/cron.h"
static int field_match(uint8_t field, uint32_t now, uint32_t max){
    if(field==AMNI_CRON_WILDCARD)return 1;
    if((uint32_t)field>max)return 0;
    return (uint32_t)field==now;
}
static int field_valid(uint8_t v, uint32_t max){
    return v==AMNI_CRON_WILDCARD||(uint32_t)v<=max;
}
void amni_cron_init(amni_cron_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_cron_add(amni_cron_ctx_t* ctx, const char* name, uint8_t minute, uint8_t hour, uint8_t dom, uint8_t month, uint8_t dow){
    if(!ctx||!name)return 0u;
    if(!field_valid(minute,59u)||!field_valid(hour,23u)||!field_valid(dom,31u)||!field_valid(month,12u)||!field_valid(dow,6u)){ctx->rejected_field++;return 0u;}
    if(dom!=AMNI_CRON_WILDCARD&&dom<1u){ctx->rejected_field++;return 0u;}
    if(month!=AMNI_CRON_WILDCARD&&month<1u){ctx->rejected_field++;return 0u;}
    for(uint32_t i=0;i<AMNI_CRON_JOBS_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_cron_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;
            j->id=ctx->next_id++;
            uint32_t k=0u;
            for(;k<AMNI_CRON_NAME_MAX-1u&&name[k];k++)j->name[k]=name[k];
            j->name[k]='\0';
            j->minute=minute;j->hour=hour;j->day_of_month=dom;j->month=month;j->day_of_week=dow;
            return j->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_cron_remove(amni_cron_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CRON_JOBS_MAX;i++){
        if(ctx->jobs[i].in_use&&ctx->jobs[i].id==id){memset(&ctx->jobs[i],0,sizeof(ctx->jobs[i]));return 1;}
    }
    return 0;
}
void amni_cron_set_time(amni_cron_ctx_t* ctx, uint32_t minute, uint32_t hour, uint32_t dom, uint32_t month, uint32_t dow){
    if(!ctx)return;
    ctx->now_minute=minute;ctx->now_hour=hour;ctx->now_dom=dom;ctx->now_month=month;ctx->now_dow=dow;
}
uint32_t amni_cron_tick(amni_cron_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t fired=0u;
    for(uint32_t i=0;i<AMNI_CRON_JOBS_MAX;i++){
        amni_cron_job_t* j=&ctx->jobs[i];
        if(!j->in_use)continue;
        if(field_match(j->minute,ctx->now_minute,59u)&&field_match(j->hour,ctx->now_hour,23u)&&field_match(j->day_of_month,ctx->now_dom,31u)&&field_match(j->month,ctx->now_month,12u)&&field_match(j->day_of_week,ctx->now_dow,6u)){
            j->last_run_ms=ctx->now_ms;
            j->run_count++;
            fired++;
            ctx->fires++;
        }
    }
    return fired;
}
uint32_t amni_cron_job_count(const amni_cron_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CRON_JOBS_MAX;i++)if(ctx->jobs[i].in_use)n++;
    return n;
}
