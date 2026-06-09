#include <string.h>
#include "amni_core/timers.h"
static void amni_timers_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_timers_init(amni_timers_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
void amni_timers_advance(amni_timers_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
amni_stimer_t* amni_timers_find(amni_timers_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_TIMERS_MAX;i++)if(ctx->timers[i].in_use&&ctx->timers[i].id==id)return &ctx->timers[i];
    return 0;
}
static amni_stimer_t* amni_timers_alloc(amni_timers_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_TIMERS_MAX;i++){
        if(!ctx->timers[i].in_use){
            amni_stimer_t* t=&ctx->timers[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;
            t->id=ctx->next_id++;
            t->enabled=1u;
            if(name)amni_timers_strcpy(t->name,name,AMNI_TIMERS_NAME_MAX);
            return t;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_timers_add_interval(amni_timers_ctx_t* ctx, const char* name, uint64_t interval_ms){
    if(!ctx||interval_ms==0ull)return 0u;
    amni_stimer_t* t=amni_timers_alloc(ctx,name);
    if(!t)return 0u;
    t->kind=AMNI_TIMERS_KIND_INTERVAL;
    t->interval_ms=interval_ms;
    t->next_fire_ms=ctx->now_ms+interval_ms;
    return t->id;
}
uint32_t amni_timers_add_calendar(amni_timers_ctx_t* ctx, const char* name, uint8_t minute, uint8_t hour, uint8_t dow){
    if(!ctx)return 0u;
    amni_stimer_t* t=amni_timers_alloc(ctx,name);
    if(!t)return 0u;
    t->kind=AMNI_TIMERS_KIND_CALENDAR;
    t->cal_minute=minute;
    t->cal_hour=hour;
    t->cal_dow=dow;
    return t->id;
}
int amni_timers_set_enabled(amni_timers_ctx_t* ctx, uint32_t id, int enabled){
    amni_stimer_t* t=amni_timers_find(ctx,id);
    if(!t)return 0;
    t->enabled=enabled?1u:0u;
    return 1;
}
uint32_t amni_timers_tick(amni_timers_ctx_t* ctx, uint8_t minute, uint8_t hour, uint8_t dow){
    if(!ctx)return 0u;
    uint32_t fired=0u;
    for(uint32_t i=0;i<AMNI_TIMERS_MAX;i++){
        amni_stimer_t* t=&ctx->timers[i];
        if(!t->in_use)continue;
        if(!t->enabled){ctx->rejected_disabled++;continue;}
        if(t->kind==AMNI_TIMERS_KIND_INTERVAL){
            if(ctx->now_ms>=t->next_fire_ms){
                t->fires++;
                ctx->total_fires++;
                fired++;
                t->next_fire_ms=ctx->now_ms+t->interval_ms;
            }
        }else{
            int m=(t->cal_minute==AMNI_TIMERS_WILDCARD)||(t->cal_minute==minute);
            int h=(t->cal_hour==AMNI_TIMERS_WILDCARD)||(t->cal_hour==hour);
            int d=(t->cal_dow==AMNI_TIMERS_WILDCARD)||(t->cal_dow==dow);
            if(m&&h&&d){
                t->fires++;
                ctx->total_fires++;
                fired++;
            }
        }
    }
    return fired;
}
