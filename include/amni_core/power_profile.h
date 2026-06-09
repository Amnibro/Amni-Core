#ifndef AMNI_CORE_POWER_PROFILE_H
#define AMNI_CORE_POWER_PROFILE_H
#include <stdint.h>
#define AMNI_POWER_PROFILES_MAX 3u
#define AMNI_POWER_NAME_MAX 16u
#define AMNI_POWER_PROFILE_BATTERY     0u
#define AMNI_POWER_PROFILE_BALANCED    1u
#define AMNI_POWER_PROFILE_PERFORMANCE 2u
#define AMNI_POWER_PROFILE_SRC_BATTERY 0u
#define AMNI_POWER_PROFILE_SRC_AC      1u
typedef struct{
    char name[AMNI_POWER_NAME_MAX];
    uint32_t in_use;
    uint32_t cpu_max_mhz;
    uint32_t gpu_max_mhz;
    uint32_t screen_brightness;
    uint32_t idle_dim_ms;
    uint32_t idle_sleep_ms;
    uint32_t turbo_enabled;
    uint32_t fan_target_rpm;
}amni_power_profile_t;
typedef struct{
    amni_power_profile_t profiles[AMNI_POWER_PROFILES_MAX];
    uint32_t active;
    uint32_t battery_pct;
    uint32_t source;
    uint32_t auto_switch;
    uint64_t switches;
    uint64_t auto_switches;
    uint64_t rejected_switches;
    uint64_t ticks_ms;
}amni_power_profile_ctx_t;
void amni_power_profile_init(amni_power_profile_ctx_t* ctx);
int amni_power_profile_set_active(amni_power_profile_ctx_t* ctx, uint32_t profile_id);
uint32_t amni_power_profile_active(const amni_power_profile_ctx_t* ctx);
const amni_power_profile_t* amni_power_profile_get(const amni_power_profile_ctx_t* ctx, uint32_t profile_id);
void amni_power_profile_set_battery(amni_power_profile_ctx_t* ctx, uint32_t pct, uint32_t source);
void amni_power_profile_set_auto(amni_power_profile_ctx_t* ctx, uint32_t enable);
void amni_power_profile_tick(amni_power_profile_ctx_t* ctx, uint64_t delta_ms);
#endif
