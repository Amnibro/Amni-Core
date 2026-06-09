#include <string.h>
#include "amni_core/timezone.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
int amni_tz_is_leap(uint32_t y){return ((y%4u==0u)&&(y%100u!=0u))||(y%400u==0u);}
uint32_t amni_tz_days_in_month(uint32_t y, uint32_t m){
    static const uint32_t d[12]={31u,28u,31u,30u,31u,30u,31u,31u,30u,31u,30u,31u};
    if(m<1u||m>12u)return 0u;
    if(m==2u&&amni_tz_is_leap(y))return 29u;
    return d[m-1u];
}
static uint32_t zeller_dow(uint32_t y, uint32_t m, uint32_t d){
    if(m<3u){m+=12u;y--;}
    uint32_t K=y%100u;
    uint32_t J=y/100u;
    int32_t h=(int32_t)(d+13u*(m+1u)/5u+K+K/4u+J/4u+5u*J)%7;
    int32_t dow=(h+6)%7;
    return (uint32_t)dow;
}
static uint32_t nth_weekday(uint32_t y, uint32_t m, uint32_t week, uint32_t target_dow){
    uint32_t first_dow=zeller_dow(y,m,1u);
    uint32_t offset=(target_dow+7u-first_dow)%7u;
    uint32_t day=1u+offset+(week-1u)*7u;
    uint32_t dim=amni_tz_days_in_month(y,m);
    while(day>dim)day-=7u;
    return day;
}
static void define(amni_tz_t* z, const char* name, const char* std, const char* dst, int32_t so, int32_t dso, uint32_t obs, uint32_t sm, uint32_t sw, uint32_t sdow, uint32_t em, uint32_t ew, uint32_t edow){
    memset(z,0,sizeof(*z));
    copy_str(z->name,name,AMNI_TZ_NAME_MAX);
    copy_str(z->std_abbr,std,AMNI_TZ_ABBR_MAX);
    copy_str(z->dst_abbr,dst,AMNI_TZ_ABBR_MAX);
    z->std_offset_min=so;
    z->dst_offset_min=dso;
    z->observes_dst=obs;
    z->dst_start_month=sm;
    z->dst_start_week=sw;
    z->dst_start_dow=sdow;
    z->dst_end_month=em;
    z->dst_end_week=ew;
    z->dst_end_dow=edow;
    z->in_use=1u;
}
void amni_tz_init(amni_tz_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    define(&ctx->zones[AMNI_TZ_UTC],"UTC","UTC","UTC",0,0,0u,0u,0u,0u,0u,0u,0u);
    define(&ctx->zones[AMNI_TZ_NEW_YORK],"America/New_York","EST","EDT",-300,-240,1u,3u,2u,0u,11u,1u,0u);
    define(&ctx->zones[AMNI_TZ_CHICAGO],"America/Chicago","CST","CDT",-360,-300,1u,3u,2u,0u,11u,1u,0u);
    define(&ctx->zones[AMNI_TZ_DENVER],"America/Denver","MST","MDT",-420,-360,1u,3u,2u,0u,11u,1u,0u);
    define(&ctx->zones[AMNI_TZ_LA],"America/Los_Angeles","PST","PDT",-480,-420,1u,3u,2u,0u,11u,1u,0u);
    define(&ctx->zones[AMNI_TZ_LONDON],"Europe/London","GMT","BST",0,60,1u,3u,5u,0u,10u,5u,0u);
    define(&ctx->zones[AMNI_TZ_BERLIN],"Europe/Berlin","CET","CEST",60,120,1u,3u,5u,0u,10u,5u,0u);
    define(&ctx->zones[AMNI_TZ_TOKYO],"Asia/Tokyo","JST","JST",540,540,0u,0u,0u,0u,0u,0u,0u);
    ctx->count=AMNI_TZ_MAX;
    ctx->active=AMNI_TZ_UTC;
}
const amni_tz_t* amni_tz_get(amni_tz_ctx_t* ctx, uint32_t id){
    if(!ctx||id>=AMNI_TZ_MAX||!ctx->zones[id].in_use)return 0;
    ctx->lookups++;
    return &ctx->zones[id];
}
uint32_t amni_tz_find_by_name(amni_tz_ctx_t* ctx, const char* name){
    if(!ctx||!name)return AMNI_TZ_MAX;
    for(uint32_t i=0;i<AMNI_TZ_MAX;i++)if(ctx->zones[i].in_use&&sceq(ctx->zones[i].name,name)){ctx->lookups++;return i;}
    return AMNI_TZ_MAX;
}
int amni_tz_set_active(amni_tz_ctx_t* ctx, uint32_t id){
    if(!ctx||id>=AMNI_TZ_MAX||!ctx->zones[id].in_use)return 0;
    ctx->active=id;
    return 1;
}
int amni_tz_is_dst(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc){
    if(!ctx||id>=AMNI_TZ_MAX||!utc)return 0;
    const amni_tz_t* z=&ctx->zones[id];
    if(!z->in_use||!z->observes_dst)return 0;
    ctx->dst_active_queries++;
    uint32_t start_day=nth_weekday(utc->year,z->dst_start_month,z->dst_start_week,z->dst_start_dow);
    uint32_t end_day=nth_weekday(utc->year,z->dst_end_month,z->dst_end_week,z->dst_end_dow);
    uint32_t m=utc->month;
    uint32_t d=utc->day;
    if(m<z->dst_start_month||m>z->dst_end_month)return 0;
    if(m>z->dst_start_month&&m<z->dst_end_month)return 1;
    if(m==z->dst_start_month&&d>=start_day)return 1;
    if(m==z->dst_end_month&&d<end_day)return 1;
    return 0;
}
int32_t amni_tz_offset_min(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc){
    if(!ctx||id>=AMNI_TZ_MAX)return 0;
    const amni_tz_t* z=&ctx->zones[id];
    if(!z->in_use)return 0;
    return amni_tz_is_dst(ctx,id,utc)?z->dst_offset_min:z->std_offset_min;
}
static void add_minutes(amni_tz_datetime_t* dt, int32_t mins){
    int64_t total=(int64_t)dt->hour*60+(int64_t)dt->minute+mins;
    int64_t day_delta=0;
    while(total<0){total+=1440;day_delta--;}
    while(total>=1440){total-=1440;day_delta++;}
    dt->hour=(uint32_t)(total/60);
    dt->minute=(uint32_t)(total%60);
    while(day_delta>0){
        uint32_t dim=amni_tz_days_in_month(dt->year,dt->month);
        if(dt->day<dim){dt->day++;}
        else{dt->day=1u;dt->month++;if(dt->month>12u){dt->month=1u;dt->year++;}}
        day_delta--;
    }
    while(day_delta<0){
        if(dt->day>1u){dt->day--;}
        else{if(dt->month>1u)dt->month--;else{dt->month=12u;dt->year--;}dt->day=amni_tz_days_in_month(dt->year,dt->month);}
        day_delta++;
    }
}
void amni_tz_convert(amni_tz_ctx_t* ctx, uint32_t id, const amni_tz_datetime_t* utc, amni_tz_datetime_t* local, const char** abbr_out){
    if(!ctx||id>=AMNI_TZ_MAX||!utc||!local)return;
    const amni_tz_t* z=&ctx->zones[id];
    if(!z->in_use)return;
    *local=*utc;
    int32_t off=amni_tz_offset_min(ctx,id,utc);
    add_minutes(local,off);
    local->weekday=zeller_dow(local->year,local->month,local->day);
    if(abbr_out)*abbr_out=amni_tz_is_dst(ctx,id,utc)?z->dst_abbr:z->std_abbr;
}
