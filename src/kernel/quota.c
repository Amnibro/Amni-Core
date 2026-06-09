#include <string.h>
#include "amni_core/quota.h"
amni_quota_user_t* amni_quota_find(amni_quota_ctx_t* ctx, uint32_t uid){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_QUOTA_USERS_MAX;i++)if(ctx->users[i].in_use&&ctx->users[i].uid==uid)return &ctx->users[i];
    return 0;
}
void amni_quota_init(amni_quota_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_quota_configure(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t soft_bytes, uint64_t hard_bytes, uint64_t grace_sec){
    if(!ctx)return 0;
    if(hard_bytes<=soft_bytes){ctx->rejected_bad_limits++;return 0;}
    if(grace_sec>AMNI_QUOTA_GRACE_MAX_SEC){ctx->rejected_bad_limits++;return 0;}
    amni_quota_user_t* u=amni_quota_find(ctx,uid);
    if(!u){
        for(uint32_t i=0;i<AMNI_QUOTA_USERS_MAX;i++){
            if(!ctx->users[i].in_use){
                u=&ctx->users[i];
                memset(u,0,sizeof(*u));
                u->in_use=1u;
                u->uid=uid;
                break;
            }
        }
        if(!u){ctx->rejected_full++;return 0;}
    }
    u->soft_bytes=soft_bytes;
    u->hard_bytes=hard_bytes;
    u->grace_sec=grace_sec;
    return 1;
}
int amni_quota_charge(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t delta_bytes){
    amni_quota_user_t* u=amni_quota_find(ctx,uid);
    if(!u)return 0;
    uint64_t new_used=u->used_bytes+delta_bytes;
    if(new_used>u->hard_bytes){ctx->rejected_hard++;return 0;}
    if(new_used>u->soft_bytes){
        if(u->over_soft_since_ms==0ull)u->over_soft_since_ms=ctx->now_ms;
        uint64_t elapsed_ms=ctx->now_ms-u->over_soft_since_ms;
        if(elapsed_ms>(u->grace_sec*1000ull)){u->over_grace_violations++;ctx->rejected_hard++;return 0;}
    }else{
        u->over_soft_since_ms=0ull;
    }
    u->used_bytes=new_used;
    return 1;
}
int amni_quota_release(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t delta_bytes){
    amni_quota_user_t* u=amni_quota_find(ctx,uid);
    if(!u)return 0;
    if(delta_bytes>u->used_bytes)u->used_bytes=0ull;
    else u->used_bytes-=delta_bytes;
    if(u->used_bytes<=u->soft_bytes)u->over_soft_since_ms=0ull;
    return 1;
}
void amni_quota_advance(amni_quota_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
