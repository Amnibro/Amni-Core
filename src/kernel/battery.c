#include <string.h>
#include "amni_core/battery.h"
void amni_bat_init(amni_bat_ctx_t* ctx, uint32_t low_pct, uint32_t crit_pct){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    if(low_pct>100u)low_pct=20u;
    if(crit_pct>low_pct)crit_pct=low_pct/2u;
    ctx->low_threshold=low_pct;
    ctx->critical_threshold=crit_pct;
    ctx->state=AMNI_BAT_STATE_DISCHARGING;
}
int amni_bat_set_present(amni_bat_ctx_t* ctx, int present){
    if(!ctx)return 0;
    ctx->present=present?1u:0u;
    return 1;
}
static void amni_bat_recheck_thresholds(amni_bat_ctx_t* ctx){
    int charging=(ctx->state==AMNI_BAT_STATE_CHARGING||ctx->state==AMNI_BAT_STATE_FULL);
    if(charging){
        ctx->low_fired=0u;
        ctx->critical_fired=0u;
        return;
    }
    if(!ctx->low_fired&&ctx->percent<=ctx->low_threshold){ctx->low_fired=1u;ctx->low_events++;}
    if(!ctx->critical_fired&&ctx->percent<=ctx->critical_threshold){ctx->critical_fired=1u;ctx->critical_events++;}
}
int amni_bat_set_percent(amni_bat_ctx_t* ctx, uint32_t pct){
    if(!ctx)return 0;
    if(pct>100u){ctx->rejected_bad_percent++;return 0;}
    ctx->percent=pct;
    amni_bat_recheck_thresholds(ctx);
    return 1;
}
int amni_bat_set_state(amni_bat_ctx_t* ctx, uint32_t state){
    if(!ctx)return 0;
    if(state>AMNI_BAT_STATE_FULL)return 0;
    if(ctx->state!=state)ctx->state_changes++;
    ctx->state=state;
    amni_bat_recheck_thresholds(ctx);
    return 1;
}
int amni_bat_should_fire_low(const amni_bat_ctx_t* ctx){
    return ctx?(int)ctx->low_fired:0;
}
int amni_bat_should_fire_critical(const amni_bat_ctx_t* ctx){
    return ctx?(int)ctx->critical_fired:0;
}
