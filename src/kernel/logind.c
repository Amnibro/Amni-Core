#include <string.h>
#include "amni_core/logind.h"
static void amni_logind_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_logind_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static int amni_logind_valid(uint32_t s){return s<=AMNI_LOGIND_STATE_CLOSING;}
void amni_logind_init(amni_logind_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_logind_create(amni_logind_ctx_t* ctx, const char* user, const char* seat){
    if(!ctx||!user||!seat)return 0u;
    if(!user[0]||!seat[0])return 0u;
    for(uint32_t i=0;i<AMNI_LOGIND_MAX;i++){
        amni_logind_sess_t* s=&ctx->sess[i];
        if(s->in_use&&amni_logind_eq(s->user,user)&&amni_logind_eq(s->seat,seat)){ctx->rejected_dup++;return 0u;}
    }
    for(uint32_t i=0;i<AMNI_LOGIND_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_logind_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;s->state=AMNI_LOGIND_STATE_ACTIVE;
            amni_logind_cpy(s->user,user,AMNI_LOGIND_USER_MAX);
            amni_logind_cpy(s->seat,seat,AMNI_LOGIND_SEAT_MAX);
            ctx->creates++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_logind_sess_t* amni_logind_find(amni_logind_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_LOGIND_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_logind_set_state(amni_logind_ctx_t* ctx, uint32_t id, uint32_t state){
    if(!ctx)return 0;
    if(!amni_logind_valid(state)){ctx->rejected_bad_state++;return 0;}
    amni_logind_sess_t* s=amni_logind_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->state=state;ctx->state_changes++;return 1;
}
int amni_logind_lock(amni_logind_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_logind_sess_t* s=amni_logind_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->locked=1u;ctx->locks++;return 1;
}
int amni_logind_unlock(amni_logind_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_logind_sess_t* s=amni_logind_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->locked=0u;ctx->unlocks++;return 1;
}
int amni_logind_close(amni_logind_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_logind_sess_t* s=amni_logind_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->in_use=0u;ctx->closes++;return 1;
}
uint32_t amni_logind_active(const amni_logind_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_LOGIND_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
