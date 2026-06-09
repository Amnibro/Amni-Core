#include <string.h>
#include "amni_core/screen_lock.h"
void amni_scrlock_init(amni_scrlock_ctx_t* ctx, uint64_t idle_threshold_ms){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->idle_threshold_ms=idle_threshold_ms;
}
void amni_scrlock_advance(amni_scrlock_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
void amni_scrlock_activity(amni_scrlock_ctx_t* ctx){
    if(!ctx)return;
    ctx->last_activity_ms=ctx->now_ms;
}
int amni_scrlock_lock(amni_scrlock_ctx_t* ctx, uint32_t uid){
    if(!ctx||uid==0u)return 0;
    if(ctx->locked){ctx->rejected_already++;return 0;}
    ctx->locked=1u;
    ctx->locker_uid=uid;
    ctx->bad_count=0u;
    ctx->backoff_until_ms=0u;
    ctx->locks++;
    return 1;
}
int amni_scrlock_tick(amni_scrlock_ctx_t* ctx, uint32_t active_uid){
    if(!ctx||active_uid==0u)return 0;
    if(ctx->locked)return 0;
    if(ctx->idle_threshold_ms==0ull)return 0;
    if(ctx->now_ms-ctx->last_activity_ms>=ctx->idle_threshold_ms){
        ctx->locked=1u;
        ctx->locker_uid=active_uid;
        ctx->bad_count=0u;
        ctx->backoff_until_ms=0u;
        ctx->auto_locks++;
        ctx->locks++;
        return 1;
    }
    return 0;
}
int amni_scrlock_unlock(amni_scrlock_ctx_t* ctx, uint32_t uid, int auth_ok){
    if(!ctx||uid==0u)return 0;
    if(!ctx->locked)return 0;
    if(ctx->backoff_until_ms!=0u&&ctx->now_ms<(uint64_t)ctx->backoff_until_ms){ctx->rejected_backoff++;return 0;}
    if(uid!=ctx->locker_uid){ctx->rejected_wrong_uid++;return 0;}
    if(!auth_ok){
        ctx->bad_count++;
        if(ctx->bad_count>=AMNI_SCRLOCK_MAX_BAD){
            ctx->backoff_until_ms=(uint32_t)(ctx->now_ms+30000ull);
            ctx->bad_count=0u;
        }
        return 0;
    }
    ctx->locked=0u;
    ctx->locker_uid=0u;
    ctx->bad_count=0u;
    ctx->backoff_until_ms=0u;
    ctx->last_activity_ms=ctx->now_ms;
    ctx->unlocks++;
    return 1;
}
int amni_scrlock_is_locked(const amni_scrlock_ctx_t* ctx){
    return ctx?(int)ctx->locked:0;
}
