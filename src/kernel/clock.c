#include <string.h>
#include "amni_core/clock.h"
void amni_clock_init(amni_clock_ctx_t* ctx, uint64_t boot_ms){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->boot_ms=boot_ms;
    ctx->now_ms=boot_ms;
    ctx->next_id=1u;
}
void amni_clock_advance(amni_clock_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    uint64_t nxt=ctx->now_ms+delta_ms;
    ctx->now_ms=(nxt<ctx->now_ms)?ctx->now_ms:nxt;
}
uint64_t amni_clock_now_ms(const amni_clock_ctx_t* ctx){
    return ctx?ctx->now_ms:0u;
}
uint64_t amni_clock_uptime_ms(const amni_clock_ctx_t* ctx){
    return ctx?(ctx->now_ms-ctx->boot_ms):0u;
}
static uint32_t timer_alloc(amni_clock_ctx_t* ctx, uint64_t fire_at, uint64_t period, amni_timer_cb_t cb, void* cbx){
    for(uint32_t i=0;i<AMNI_CLOCK_MAX_TIMERS;i++){
        if(!ctx->timers[i].active){
            amni_timer_t* t=&ctx->timers[i];
            t->id=ctx->next_id++;
            t->fire_at_ms=fire_at;
            t->period_ms=period;
            t->cb=cb;
            t->ctx=cbx;
            t->active=1u;
            return t->id;
        }
    }
    return 0u;
}
uint32_t amni_clock_timer_once(amni_clock_ctx_t* ctx, uint64_t delay_ms, amni_timer_cb_t cb, void* cb_ctx){
    return (ctx&&cb)?timer_alloc(ctx,ctx->now_ms+delay_ms,0u,cb,cb_ctx):0u;
}
uint32_t amni_clock_timer_periodic(amni_clock_ctx_t* ctx, uint64_t period_ms, amni_timer_cb_t cb, void* cb_ctx){
    return (ctx&&cb&&period_ms>0u)?timer_alloc(ctx,ctx->now_ms+period_ms,period_ms,cb,cb_ctx):0u;
}
int amni_clock_timer_cancel(amni_clock_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_CLOCK_MAX_TIMERS;i++){
        if(ctx->timers[i].id==id&&ctx->timers[i].active){
            ctx->timers[i].active=0u;
            return 1;
        }
    }
    return 0;
}
int amni_clock_tick(amni_clock_ctx_t* ctx){
    if(!ctx)return 0;
    int fired=0;
    for(uint32_t i=0;i<AMNI_CLOCK_MAX_TIMERS;i++){
        amni_timer_t* t=&ctx->timers[i];
        if(!t->active)continue;
        if(ctx->now_ms>=t->fire_at_ms){
            if(t->cb)t->cb(t->ctx);
            fired++;
            if(t->period_ms>0u)t->fire_at_ms+=t->period_ms;
            else t->active=0u;
        }
    }
    return fired;
}
uint64_t amni_datetime_to_epoch_ms(const amni_datetime_t* dt){
    if(!dt)return 0u;
    static const uint16_t mdays[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    uint64_t days=0u;
    for(int y=1970;y<(int)dt->year;y++){
        int leap=((y%4==0&&y%100!=0)||y%400==0)?1:0;
        days+=(uint64_t)(365+leap);
    }
    for(uint8_t m=1;m<dt->month&&m<=12u;m++){
        days+=mdays[m-1u];
        int leap=((dt->year%4==0&&dt->year%100!=0)||dt->year%400==0)?1:0;
        if(m==2u&&leap)days+=1u;
    }
    days+=(uint64_t)(dt->day>0u?dt->day-1u:0u);
    uint64_t s=days*86400u+(uint64_t)dt->hour*3600u+(uint64_t)dt->minute*60u+dt->second;
    return s*1000u+dt->nanosecond/1000000u;
}
