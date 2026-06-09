#ifndef AMNI_CORE_POWER_H
#define AMNI_CORE_POWER_H
#include <stdint.h>
typedef enum{
    AMNI_POWER_STATE_ACTIVE=0,
    AMNI_POWER_STATE_IDLE_C1,
    AMNI_POWER_STATE_IDLE_C2,
    AMNI_POWER_STATE_IDLE_C3,
    AMNI_POWER_STATE_SUSPEND,
    AMNI_POWER_STATE_HIBERNATE
}amni_power_state_t;
typedef enum{
    AMNI_POWER_SOURCE_AC=0,
    AMNI_POWER_SOURCE_BATTERY,
    AMNI_POWER_SOURCE_UNKNOWN
}amni_power_source_t;
typedef struct{
    amni_power_state_t state;
    amni_power_source_t source;
    uint8_t battery_percent;
    uint16_t battery_mwh;
    uint16_t battery_capacity_mwh;
    uint32_t idle_hints;
    uint32_t suspend_count;
    uint32_t wake_count;
}amni_power_ctx_t;
void amni_power_init(amni_power_ctx_t* ctx);
int amni_power_set_state(amni_power_ctx_t* ctx, amni_power_state_t s);
int amni_power_update_battery(amni_power_ctx_t* ctx, uint16_t mwh, uint16_t capacity_mwh);
int amni_power_idle_hint(amni_power_ctx_t* ctx, amni_power_state_t s);
int amni_power_suspend(amni_power_ctx_t* ctx);
int amni_power_resume(amni_power_ctx_t* ctx);
int amni_power_shutdown(amni_power_ctx_t* ctx);
int amni_power_reboot(amni_power_ctx_t* ctx);
const char* amni_power_state_name(amni_power_state_t s);
#endif
