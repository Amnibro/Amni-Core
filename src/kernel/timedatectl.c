#include <string.h>
#include "amni_core/timedatectl.h"
static void amni_tdc_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_tdc_len(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_tdc_init(amni_tdc_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_tdc_set_tz(amni_tdc_ctx_t* ctx, const char* tz){
    if(!ctx||!tz)return 0;
    uint32_t n=amni_tdc_len(tz);
    if(n==0u||n>=AMNI_TDC_TZ_MAX){ctx->rejected_bad_tz++;return 0;}
    amni_tdc_cpy(ctx->tz,tz,AMNI_TDC_TZ_MAX);ctx->tz_sets++;return 1;
}
int amni_tdc_set_ntp(amni_tdc_ctx_t* ctx, uint32_t enabled){
    if(!ctx)return 0;
    ctx->ntp_enabled=enabled?1u:0u;ctx->ntp_toggles++;return 1;
}
int amni_tdc_set_rtc(amni_tdc_ctx_t* ctx, uint32_t local_rtc){
    if(!ctx)return 0;
    ctx->local_rtc=local_rtc?1u:0u;ctx->rtc_toggles++;return 1;
}
int amni_tdc_set_time(amni_tdc_ctx_t* ctx, uint64_t epoch){
    if(!ctx)return 0;
    if(ctx->ntp_enabled){ctx->rejected_ntp_busy++;return 0;}
    ctx->set_time=epoch;ctx->time_sets++;return 1;
}
