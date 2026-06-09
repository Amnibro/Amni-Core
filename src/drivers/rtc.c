#include <string.h>
#include "amni_core/rtc.h"
static const uint16_t days_before_month[13]={0,31,59,90,120,151,181,212,243,273,304,334,365};
static int is_leap(uint16_t y){return (y%4==0u&&y%100!=0u)||(y%400==0u);}
void amni_rtc_init(amni_rtc_ctx_t* ctx, amni_rtc_read_fn read, void* priv){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->read=read;
    ctx->priv=priv;
    ctx->century_reg=AMNI_RTC_REG_CENTURY;
}
void amni_rtc_set_century_reg(amni_rtc_ctx_t* ctx, uint8_t reg){
    if(!ctx)return;
    ctx->century_reg=reg;
    ctx->have_century=reg?1u:0u;
}
uint8_t amni_rtc_bcd_to_bin(uint8_t v){return (uint8_t)(((v>>4)&0x0Fu)*10u+(v&0x0Fu));}
static int uip(amni_rtc_ctx_t* ctx){
    uint8_t a=ctx->read(AMNI_RTC_REG_STATUS_A,ctx->priv);
    return (a&AMNI_RTC_STATUS_A_UIP)?1:0;
}
int amni_rtc_read(amni_rtc_ctx_t* ctx, amni_rtc_time_t* out){
    if(!ctx||!ctx->read||!out){if(ctx)ctx->errors++;return 0;}
    uint32_t tries=0u;
    while(uip(ctx)){
        tries++;
        if(tries>1000u){ctx->errors++;return 0;}
        ctx->uip_retries++;
    }
    uint8_t sec=ctx->read(AMNI_RTC_REG_SECONDS,ctx->priv);
    uint8_t min=ctx->read(AMNI_RTC_REG_MINUTES,ctx->priv);
    uint8_t hr=ctx->read(AMNI_RTC_REG_HOURS,ctx->priv);
    uint8_t dow=ctx->read(AMNI_RTC_REG_DOW,ctx->priv);
    uint8_t dom=ctx->read(AMNI_RTC_REG_DOM,ctx->priv);
    uint8_t mon=ctx->read(AMNI_RTC_REG_MONTH,ctx->priv);
    uint8_t yr=ctx->read(AMNI_RTC_REG_YEAR,ctx->priv);
    uint8_t cent=ctx->have_century?ctx->read(ctx->century_reg,ctx->priv):20u;
    uint8_t b=ctx->read(AMNI_RTC_REG_STATUS_B,ctx->priv);
    uint8_t pm=0u;
    if((b&AMNI_RTC_STATUS_B_24H)==0u&&(hr&0x80u)){pm=1u;hr&=0x7Fu;}
    if((b&AMNI_RTC_STATUS_B_BIN)==0u){
        sec=amni_rtc_bcd_to_bin(sec);
        min=amni_rtc_bcd_to_bin(min);
        hr=amni_rtc_bcd_to_bin(hr);
        dom=amni_rtc_bcd_to_bin(dom);
        mon=amni_rtc_bcd_to_bin(mon);
        yr=amni_rtc_bcd_to_bin(yr);
        if(ctx->have_century)cent=amni_rtc_bcd_to_bin(cent);
    }
    if(pm&&hr<12u)hr=(uint8_t)(hr+12u);
    if(pm&&hr==24u)hr=12u;
    out->second=sec;
    out->minute=min;
    out->hour=hr;
    out->dow=dow;
    out->day=dom;
    out->month=mon;
    out->year=(uint16_t)cent*100u+yr;
    ctx->reads++;
    return 1;
}
uint64_t amni_rtc_to_epoch_ms(const amni_rtc_time_t* t){
    if(!t||t->year<1970u||t->month<1u||t->month>12u||t->day<1u||t->day>31u)return 0ull;
    uint64_t days=0ull;
    for(uint16_t y=1970u;y<t->year;y++)days+=is_leap(y)?366u:365u;
    days+=days_before_month[t->month-1u];
    if(t->month>2u&&is_leap(t->year))days+=1u;
    days+=(uint64_t)(t->day-1u);
    uint64_t secs=days*86400ull+(uint64_t)t->hour*3600ull+(uint64_t)t->minute*60ull+(uint64_t)t->second;
    return secs*1000ull;
}
