#include <string.h>
#include "amni_core/updater.h"
static int hash_nonzero(const uint8_t* h){for(uint32_t i=0;i<AMNI_UPDATER_HASH_BYTES;i++)if(h[i])return 1;return 0;}
static int sig_nonzero(const uint8_t* s){for(uint32_t i=0;i<AMNI_UPDATER_SIG_BYTES;i++)if(s[i])return 1;return 0;}
void amni_updater_init(amni_updater_ctx_t* ctx, uint32_t current_version, const uint8_t* current_hash){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->active_slot=0u;
    ctx->staged_slot=1u;
    ctx->state=AMNI_UPDATER_STATE_IDLE;
    ctx->current_version=current_version;
    ctx->slots[0].in_use=1u;
    ctx->slots[0].version=current_version;
    if(current_hash)memcpy(ctx->slots[0].hash,current_hash,AMNI_UPDATER_HASH_BYTES);
}
int amni_updater_verify(amni_updater_ctx_t* ctx, uint32_t new_version, const uint8_t* new_hash, const uint8_t* signature, uint32_t sig_len){
    if(!ctx||!new_hash||!signature)return 0;
    if(sig_len!=AMNI_UPDATER_SIG_BYTES||!sig_nonzero(signature)){ctx->rejected_signature++;return 0;}
    if(!hash_nonzero(new_hash)){ctx->rejected_hash++;return 0;}
    if(new_version<=ctx->current_version){ctx->rejected_version++;return 0;}
    amni_updater_slot_t* s=&ctx->slots[ctx->staged_slot];
    memset(s,0,sizeof(*s));
    s->in_use=1u;
    s->version=new_version;
    memcpy(s->hash,new_hash,AMNI_UPDATER_HASH_BYTES);
    ctx->state=AMNI_UPDATER_STATE_VERIFIED;
    ctx->verified++;
    return 1;
}
int amni_updater_apply(amni_updater_ctx_t* ctx){
    if(!ctx||ctx->state!=AMNI_UPDATER_STATE_VERIFIED)return 0;
    amni_updater_slot_t* s=&ctx->slots[ctx->staged_slot];
    s->applied_at_ms=ctx->now_ms;
    uint32_t old=ctx->active_slot;
    ctx->active_slot=ctx->staged_slot;
    ctx->staged_slot=old;
    ctx->current_version=s->version;
    ctx->state=AMNI_UPDATER_STATE_APPLIED;
    ctx->applied++;
    return 1;
}
int amni_updater_rollback(amni_updater_ctx_t* ctx){
    if(!ctx||ctx->state!=AMNI_UPDATER_STATE_APPLIED)return 0;
    amni_updater_slot_t* prev=&ctx->slots[ctx->staged_slot];
    if(!prev->in_use)return 0;
    uint32_t old=ctx->active_slot;
    ctx->active_slot=ctx->staged_slot;
    ctx->staged_slot=old;
    ctx->current_version=prev->version;
    ctx->state=AMNI_UPDATER_STATE_ROLLBACK;
    ctx->rolled_back++;
    return 1;
}
uint32_t amni_updater_active_version(const amni_updater_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->current_version;
}
