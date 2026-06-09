#include <string.h>
#include "amni_core/power_profile.h"
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static void set_profile(amni_power_profile_t* p, const char* name, uint32_t cpu, uint32_t gpu, uint32_t bright, uint32_t dim, uint32_t sleep, uint32_t turbo, uint32_t fan){
    memset(p,0,sizeof(*p));
    copy_str(p->name,name,AMNI_POWER_NAME_MAX);
    p->in_use=1u;
    p->cpu_max_mhz=cpu;
    p->gpu_max_mhz=gpu;
    p->screen_brightness=bright;
    p->idle_dim_ms=dim;
    p->idle_sleep_ms=sleep;
    p->turbo_enabled=turbo;
    p->fan_target_rpm=fan;
}
void amni_power_profile_init(amni_power_profile_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    set_profile(&ctx->profiles[AMNI_POWER_PROFILE_BATTERY],"battery",1200u,600u,30u,30000u,120000u,0u,1200u);
    set_profile(&ctx->profiles[AMNI_POWER_PROFILE_BALANCED],"balanced",2400u,1200u,60u,60000u,300000u,0u,2400u);
    set_profile(&ctx->profiles[AMNI_POWER_PROFILE_PERFORMANCE],"performance",4800u,2400u,90u,120000u,600000u,1u,3600u);
    ctx->active=AMNI_POWER_PROFILE_BALANCED;
    ctx->battery_pct=100u;
    ctx->source=AMNI_POWER_PROFILE_SRC_AC;
    ctx->auto_switch=1u;
}
int amni_power_profile_set_active(amni_power_profile_ctx_t* ctx, uint32_t profile_id){
    if(!ctx||profile_id>=AMNI_POWER_PROFILES_MAX||!ctx->profiles[profile_id].in_use){if(ctx)ctx->rejected_switches++;return 0;}
    if(ctx->active!=profile_id){ctx->active=profile_id;ctx->switches++;}
    return 1;
}
uint32_t amni_power_profile_active(const amni_power_profile_ctx_t* ctx){return ctx?ctx->active:AMNI_POWER_PROFILE_BALANCED;}
const amni_power_profile_t* amni_power_profile_get(const amni_power_profile_ctx_t* ctx, uint32_t profile_id){
    if(!ctx||profile_id>=AMNI_POWER_PROFILES_MAX||!ctx->profiles[profile_id].in_use)return 0;
    return &ctx->profiles[profile_id];
}
void amni_power_profile_set_battery(amni_power_profile_ctx_t* ctx, uint32_t pct, uint32_t source){
    if(!ctx)return;
    ctx->battery_pct=pct>100u?100u:pct;
    ctx->source=source?AMNI_POWER_PROFILE_SRC_AC:AMNI_POWER_PROFILE_SRC_BATTERY;
}
void amni_power_profile_set_auto(amni_power_profile_ctx_t* ctx, uint32_t enable){if(ctx)ctx->auto_switch=enable?1u:0u;}
void amni_power_profile_tick(amni_power_profile_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->ticks_ms+=delta_ms;
    if(!ctx->auto_switch)return;
    uint32_t target=ctx->active;
    if(ctx->source==AMNI_POWER_PROFILE_SRC_AC)target=AMNI_POWER_PROFILE_PERFORMANCE;
    else if(ctx->battery_pct<=20u)target=AMNI_POWER_PROFILE_BATTERY;
    else target=AMNI_POWER_PROFILE_BALANCED;
    if(target!=ctx->active){ctx->active=target;ctx->switches++;ctx->auto_switches++;}
}
