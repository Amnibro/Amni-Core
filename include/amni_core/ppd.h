#ifndef AMNI_CORE_PPD_H
#define AMNI_CORE_PPD_H
#include <stdint.h>
#define AMNI_PPD_POWER_SAVER  0u
#define AMNI_PPD_BALANCED     1u
#define AMNI_PPD_PERFORMANCE  2u
typedef struct{
    uint32_t current;
    uint32_t on_ac_default;
    uint32_t on_battery_default;
    uint64_t switches;
    uint64_t noop_switches;
    uint64_t ac_applies;
    uint64_t battery_applies;
    uint64_t visits[3];
    uint64_t rejected_bad_profile;
}amni_ppd_ctx_t;
void amni_ppd_init(amni_ppd_ctx_t* ctx, uint32_t on_ac_default, uint32_t on_battery_default);
int amni_ppd_switch(amni_ppd_ctx_t* ctx, uint32_t profile);
int amni_ppd_apply_ac(amni_ppd_ctx_t* ctx);
int amni_ppd_apply_battery(amni_ppd_ctx_t* ctx);
uint32_t amni_ppd_current(const amni_ppd_ctx_t* ctx);
#endif
