#ifndef AMNI_CORE_TIMEDATECTL_H
#define AMNI_CORE_TIMEDATECTL_H
#include <stdint.h>
#define AMNI_TDC_TZ_MAX 48
typedef struct{
    char tz[AMNI_TDC_TZ_MAX];
    uint32_t local_rtc;
    uint32_t ntp_enabled;
    uint64_t set_time;
    uint64_t tz_sets;
    uint64_t time_sets;
    uint64_t ntp_toggles;
    uint64_t rtc_toggles;
    uint64_t rejected_bad_tz;
    uint64_t rejected_ntp_busy;
}amni_tdc_ctx_t;
void amni_tdc_init(amni_tdc_ctx_t* ctx);
int amni_tdc_set_tz(amni_tdc_ctx_t* ctx, const char* tz);
int amni_tdc_set_ntp(amni_tdc_ctx_t* ctx, uint32_t enabled);
int amni_tdc_set_rtc(amni_tdc_ctx_t* ctx, uint32_t local_rtc);
int amni_tdc_set_time(amni_tdc_ctx_t* ctx, uint64_t epoch);
#endif
