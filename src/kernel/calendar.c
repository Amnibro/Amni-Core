#include <string.h>
#include "amni_core/calendar.h"
#define AMNI_CAL_DAY_MS 86400000ull
#define AMNI_CAL_WEEK_MS (7ull*AMNI_CAL_DAY_MS)
#define AMNI_CAL_MONTH_MS (30ull*AMNI_CAL_DAY_MS)
static void amni_cal_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_cal_init(amni_cal_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_cal_event_t* amni_cal_find(amni_cal_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CAL_EVENTS_MAX;i++)if(ctx->events[i].in_use&&ctx->events[i].id==id)return &ctx->events[i];
    return 0;
}
uint32_t amni_cal_add(amni_cal_ctx_t* ctx, const char* title, uint64_t start_ms, uint64_t end_ms, uint32_t rrule){
    if(!ctx||!title||!title[0])return 0u;
    if(end_ms<start_ms){ctx->rejected_bad_range++;return 0u;}
    if(rrule>AMNI_CAL_RRULE_MONTHLY){ctx->rejected_bad_rrule++;return 0u;}
    for(uint32_t i=0;i<AMNI_CAL_EVENTS_MAX;i++){
        if(!ctx->events[i].in_use){
            amni_cal_event_t* e=&ctx->events[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_cal_strcpy(e->title,title,AMNI_CAL_TITLE_MAX);
            e->start_ms=start_ms;
            e->end_ms=end_ms;
            e->rrule=rrule;
            ctx->adds++;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_cal_remove(amni_cal_ctx_t* ctx, uint32_t id){
    amni_cal_event_t* e=amni_cal_find(ctx,id);
    if(!e)return 0;
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
int amni_cal_occurs_at(const amni_cal_event_t* e, uint64_t at_ms){
    if(!e||!e->in_use)return 0;
    uint64_t dur=e->end_ms-e->start_ms;
    if(at_ms>=e->start_ms&&at_ms<=e->end_ms)return 1;
    if(e->rrule==AMNI_CAL_RRULE_NONE||at_ms<e->start_ms)return 0;
    uint64_t step;
    switch(e->rrule){
        case AMNI_CAL_RRULE_DAILY: step=AMNI_CAL_DAY_MS;break;
        case AMNI_CAL_RRULE_WEEKLY: step=AMNI_CAL_WEEK_MS;break;
        case AMNI_CAL_RRULE_MONTHLY: step=AMNI_CAL_MONTH_MS;break;
        default: return 0;
    }
    uint64_t delta=at_ms-e->start_ms;
    uint64_t k=delta/step;
    uint64_t occ_start=e->start_ms+k*step;
    return at_ms>=occ_start&&at_ms<=occ_start+dur;
}
uint32_t amni_cal_query_range(const amni_cal_ctx_t* ctx, uint64_t from_ms, uint64_t to_ms, uint32_t* out_ids, uint32_t out_max){
    if(!ctx||!out_ids||out_max==0u||to_ms<from_ms)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CAL_EVENTS_MAX&&n<out_max;i++){
        const amni_cal_event_t* e=&ctx->events[i];
        if(!e->in_use)continue;
        int hit=0;
        if(e->rrule==AMNI_CAL_RRULE_NONE){
            hit=(e->start_ms<=to_ms&&e->end_ms>=from_ms);
        }else{
            for(uint64_t t=from_ms;t<=to_ms&&!hit;t+=AMNI_CAL_DAY_MS){
                if(amni_cal_occurs_at(e,t))hit=1;
            }
            if(!hit&&amni_cal_occurs_at(e,to_ms))hit=1;
        }
        if(hit)out_ids[n++]=e->id;
    }
    return n;
}
