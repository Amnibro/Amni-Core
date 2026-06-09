#include <string.h>
#include "amni_core/power.h"
void amni_power_init(amni_power_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->state=AMNI_POWER_STATE_ACTIVE;
    ctx->source=AMNI_POWER_SOURCE_UNKNOWN;
    ctx->battery_percent=100u;
    ctx->battery_capacity_mwh=50000u;
    ctx->battery_mwh=50000u;
}
int amni_power_set_state(amni_power_ctx_t* ctx, amni_power_state_t s){
    if(!ctx)return 0;
    ctx->state=s;
    return 1;
}
int amni_power_update_battery(amni_power_ctx_t* ctx, uint16_t mwh, uint16_t capacity_mwh){
    if(!ctx||capacity_mwh==0u||mwh>capacity_mwh)return 0;
    ctx->battery_mwh=mwh;
    ctx->battery_capacity_mwh=capacity_mwh;
    ctx->battery_percent=(uint8_t)(((uint32_t)mwh*100u)/capacity_mwh);
    ctx->source=(mwh<capacity_mwh)?AMNI_POWER_SOURCE_BATTERY:AMNI_POWER_SOURCE_AC;
    return 1;
}
int amni_power_idle_hint(amni_power_ctx_t* ctx, amni_power_state_t s){
    if(!ctx)return 0;
    if(s<AMNI_POWER_STATE_IDLE_C1||s>AMNI_POWER_STATE_IDLE_C3)return 0;
    ctx->idle_hints++;
    ctx->state=s;
    return 1;
}
int amni_power_suspend(amni_power_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->state=AMNI_POWER_STATE_SUSPEND;
    ctx->suspend_count++;
    return 1;
}
int amni_power_resume(amni_power_ctx_t* ctx){
    if(!ctx||ctx->state!=AMNI_POWER_STATE_SUSPEND)return 0;
    ctx->state=AMNI_POWER_STATE_ACTIVE;
    ctx->wake_count++;
    return 1;
}
int amni_power_shutdown(amni_power_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->state=AMNI_POWER_STATE_HIBERNATE;
    return 1;
}
int amni_power_reboot(amni_power_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->state=AMNI_POWER_STATE_ACTIVE;
    ctx->suspend_count=0u;
    ctx->wake_count=0u;
    return 1;
}
const char* amni_power_state_name(amni_power_state_t s){
    switch(s){
    case AMNI_POWER_STATE_ACTIVE:return "ACTIVE";
    case AMNI_POWER_STATE_IDLE_C1:return "C1";
    case AMNI_POWER_STATE_IDLE_C2:return "C2";
    case AMNI_POWER_STATE_IDLE_C3:return "C3";
    case AMNI_POWER_STATE_SUSPEND:return "SUSPEND";
    case AMNI_POWER_STATE_HIBERNATE:return "HIBERNATE";
    default:return "?";
    }
}
