#include <string.h>
#include "amni_core/suspend.h"
static int valid_state(uint32_t s){return s==AMNI_SUSPEND_S0||s==AMNI_SUSPEND_S1||s==AMNI_SUSPEND_S3||s==AMNI_SUSPEND_S4;}
static void run_quiesces(amni_suspend_ctx_t* ctx){
    for(uint32_t i=0;i<AMNI_SUSPEND_QUIESCE_MAX;i++){
        amni_quiesce_cb_t* q=&ctx->quiesces[i];
        if(q->in_use&&q->fn){q->fn(q->ctx);q->calls++;}
    }
}
void amni_suspend_init(amni_suspend_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->state=AMNI_SUSPEND_S0;
    ctx->target_state=AMNI_SUSPEND_S0;
    ctx->wake_mask=(1u<<AMNI_SUSPEND_WAKE_POWER_BUTTON)|(1u<<AMNI_SUSPEND_WAKE_LID);
}
int amni_suspend_register_quiesce(amni_suspend_ctx_t* ctx, amni_quiesce_fn fn, void* cb_ctx){
    if(!ctx||!fn)return 0;
    for(uint32_t i=0;i<AMNI_SUSPEND_QUIESCE_MAX;i++){
        if(!ctx->quiesces[i].in_use){
            ctx->quiesces[i].in_use=1u;
            ctx->quiesces[i].fn=fn;
            ctx->quiesces[i].ctx=cb_ctx;
            return 1;
        }
    }
    return 0;
}
int amni_suspend_set_wake_source(amni_suspend_ctx_t* ctx, uint32_t source, uint32_t enabled){
    if(!ctx||source>=AMNI_SUSPEND_WAKE_MAX)return 0;
    if(enabled)ctx->wake_mask|=(1u<<source);
    else ctx->wake_mask&=~(1u<<source);
    return 1;
}
int amni_suspend_is_wake_enabled(const amni_suspend_ctx_t* ctx, uint32_t source){
    if(!ctx||source>=AMNI_SUSPEND_WAKE_MAX)return 0;
    return (ctx->wake_mask>>source)&1u;
}
int amni_suspend_enter(amni_suspend_ctx_t* ctx, uint32_t target){
    if(!ctx)return 0;
    if(!valid_state(target)){ctx->rejected_bad_state++;return 0;}
    if(ctx->state!=AMNI_SUSPEND_S0){ctx->rejected_bad_state++;return 0;}
    if(target==AMNI_SUSPEND_S0)return 1;
    run_quiesces(ctx);
    ctx->state=target;
    ctx->target_state=target;
    ctx->enter_count[target]++;
    ctx->last_suspend_ms=ctx->now_ms;
    return 1;
}
int amni_suspend_wake(amni_suspend_ctx_t* ctx, uint32_t source){
    if(!ctx||source>=AMNI_SUSPEND_WAKE_MAX)return 0;
    if(ctx->state==AMNI_SUSPEND_S0)return 0;
    if(((ctx->wake_mask>>source)&1u)==0u){ctx->rejected_masked_wake++;return 0;}
    ctx->total_suspended_ms+=ctx->now_ms-ctx->last_suspend_ms;
    ctx->state=AMNI_SUSPEND_S0;
    ctx->target_state=AMNI_SUSPEND_S0;
    ctx->wake_count[source]++;
    return 1;
}
uint32_t amni_suspend_state(const amni_suspend_ctx_t* ctx){return ctx?ctx->state:AMNI_SUSPEND_S0;}
void amni_suspend_advance(amni_suspend_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
