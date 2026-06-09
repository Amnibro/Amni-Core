#include <string.h>
#include "amni_core/ppd.h"
static int amni_ppd_valid(uint32_t p){return p<=AMNI_PPD_PERFORMANCE;}
void amni_ppd_init(amni_ppd_ctx_t* ctx, uint32_t on_ac_default, uint32_t on_battery_default){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->current=amni_ppd_valid(on_ac_default)?on_ac_default:AMNI_PPD_BALANCED;
    ctx->on_ac_default=amni_ppd_valid(on_ac_default)?on_ac_default:AMNI_PPD_BALANCED;
    ctx->on_battery_default=amni_ppd_valid(on_battery_default)?on_battery_default:AMNI_PPD_POWER_SAVER;
    ctx->visits[ctx->current]=1ull;
}
int amni_ppd_switch(amni_ppd_ctx_t* ctx, uint32_t profile){
    if(!ctx)return 0;
    if(!amni_ppd_valid(profile)){ctx->rejected_bad_profile++;return 0;}
    if(ctx->current==profile){ctx->noop_switches++;return 1;}
    ctx->current=profile;ctx->switches++;ctx->visits[profile]++;return 1;
}
int amni_ppd_apply_ac(amni_ppd_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->ac_applies++;
    return amni_ppd_switch(ctx,ctx->on_ac_default);
}
int amni_ppd_apply_battery(amni_ppd_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->battery_applies++;
    return amni_ppd_switch(ctx,ctx->on_battery_default);
}
uint32_t amni_ppd_current(const amni_ppd_ctx_t* ctx){
    return ctx?ctx->current:AMNI_PPD_BALANCED;
}
