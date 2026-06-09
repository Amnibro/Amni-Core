#include <string.h>
#include "amni_core/geolocation.h"
void amni_geo_init(amni_geo_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
void amni_geo_advance(amni_geo_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
int amni_geo_update(amni_geo_ctx_t* ctx, int32_t lat_millideg, int32_t lon_millideg, uint32_t accuracy_m){
    if(!ctx)return 0;
    if(lat_millideg<-90000||lat_millideg>90000){ctx->rejected_bad_lat++;return 0;}
    if(lon_millideg<-180000||lon_millideg>180000){ctx->rejected_bad_lon++;return 0;}
    if(accuracy_m>100000u){ctx->rejected_bad_accuracy++;return 0;}
    ctx->has_fix=1u;
    ctx->lat_millideg=lat_millideg;
    ctx->lon_millideg=lon_millideg;
    ctx->accuracy_m=accuracy_m;
    ctx->last_update_ms=ctx->now_ms;
    ctx->updates++;
    return 1;
}
int amni_geo_clear(amni_geo_ctx_t* ctx){
    if(!ctx||!ctx->has_fix)return 0;
    ctx->has_fix=0u;
    ctx->lat_millideg=0;
    ctx->lon_millideg=0;
    ctx->accuracy_m=0u;
    return 1;
}
int amni_geo_is_daytime(const amni_geo_ctx_t* ctx, uint32_t hour_utc){
    if(!ctx||!ctx->has_fix)return -1;
    int32_t lon_off_hours=ctx->lon_millideg/15000;
    int32_t local=(int32_t)hour_utc+lon_off_hours;
    while(local<0)local+=24;
    while(local>=24)local-=24;
    return local>=6&&local<18?1:0;
}
