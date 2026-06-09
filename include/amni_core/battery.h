#ifndef AMNI_CORE_BATTERY_H
#define AMNI_CORE_BATTERY_H
#include <stdint.h>
#define AMNI_BAT_STATE_DISCHARGING 0u
#define AMNI_BAT_STATE_CHARGING 1u
#define AMNI_BAT_STATE_FULL 2u
typedef struct{
    uint32_t present;
    uint32_t percent;
    uint32_t state;
    uint32_t low_threshold;
    uint32_t critical_threshold;
    uint32_t low_fired;
    uint32_t critical_fired;
    uint64_t low_events;
    uint64_t critical_events;
    uint64_t state_changes;
    uint64_t rejected_bad_percent;
    uint64_t rejected_bad_threshold;
}amni_bat_ctx_t;
void amni_bat_init(amni_bat_ctx_t* ctx, uint32_t low_pct, uint32_t crit_pct);
int amni_bat_set_present(amni_bat_ctx_t* ctx, int present);
int amni_bat_set_percent(amni_bat_ctx_t* ctx, uint32_t pct);
int amni_bat_set_state(amni_bat_ctx_t* ctx, uint32_t state);
int amni_bat_should_fire_low(const amni_bat_ctx_t* ctx);
int amni_bat_should_fire_critical(const amni_bat_ctx_t* ctx);
#endif
