#include <string.h>
#include "amni_core/rtkit_sched.h"
void amni_rtkit_init(amni_rtkit_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->ceiling=AMNI_RTKIT_PRIO_CEILING;
}
static amni_rtkit_grant_t* amni_rtkit_find(amni_rtkit_ctx_t* ctx, uint32_t tid){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_RTKIT_MAX;i++)if(ctx->grants[i].in_use&&ctx->grants[i].tid==tid)return &ctx->grants[i];
    return 0;
}
int amni_rtkit_grant(amni_rtkit_ctx_t* ctx, uint32_t tid, uint32_t priority, uint32_t nice){
    if(!ctx)return 0;
    if(tid==0u){ctx->rejected_bad_tid++;return 0;}
    if(priority>ctx->ceiling){ctx->rejected_above_ceiling++;return 0;}
    if(amni_rtkit_find(ctx,tid)){ctx->rejected_dup_tid++;return 0;}
    for(uint32_t i=0;i<AMNI_RTKIT_MAX;i++){
        if(!ctx->grants[i].in_use){
            amni_rtkit_grant_t* g=&ctx->grants[i];
            memset(g,0,sizeof(*g));
            g->in_use=1u;
            g->tid=tid;
            g->priority=priority;
            g->nice=nice;
            ctx->grants_ok++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_rtkit_revoke(amni_rtkit_ctx_t* ctx, uint32_t tid){
    amni_rtkit_grant_t* g=amni_rtkit_find(ctx,tid);
    if(!g){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(g,0,sizeof(*g));
    ctx->revokes_ok++;
    return 1;
}
uint32_t amni_rtkit_priority_of(const amni_rtkit_ctx_t* ctx, uint32_t tid){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_RTKIT_MAX;i++)if(ctx->grants[i].in_use&&ctx->grants[i].tid==tid)return ctx->grants[i].priority;
    return 0u;
}
uint32_t amni_rtkit_count(const amni_rtkit_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_RTKIT_MAX;i++)if(ctx->grants[i].in_use)n++;
    return n;
}
