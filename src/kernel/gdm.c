#include <string.h>
#include "amni_core/gdm.h"
static void amni_gdm_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gdm_valid(uint32_t s){return s<=AMNI_GDM_STATE_CLOSED;}
void amni_gdm_init(amni_gdm_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
void amni_gdm_start_greeter(amni_gdm_ctx_t* ctx){if(ctx){ctx->greeter_up=1u;ctx->greeter_starts++;}}
void amni_gdm_stop_greeter(amni_gdm_ctx_t* ctx){if(ctx){ctx->greeter_up=0u;ctx->greeter_stops++;}}
uint32_t amni_gdm_begin_login(amni_gdm_ctx_t* ctx, const char* user, uint32_t auto_login){
    if(!ctx||!user||!user[0])return 0u;
    if(!ctx->greeter_up&&!auto_login){ctx->rejected_no_greeter++;return 0u;}
    for(uint32_t i=0;i<AMNI_GDM_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_gdm_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;s->state=auto_login?AMNI_GDM_STATE_ACTIVE:AMNI_GDM_STATE_AUTH;
            s->auto_login=auto_login?1u:0u;
            amni_gdm_cpy(s->user,user,AMNI_GDM_USER_MAX);
            ctx->logins++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_gdm_sess_t* amni_gdm_find(amni_gdm_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_GDM_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_gdm_set_state(amni_gdm_ctx_t* ctx, uint32_t id, uint32_t state){
    if(!ctx)return 0;
    if(!amni_gdm_valid(state)){ctx->rejected_bad_state++;return 0;}
    amni_gdm_sess_t* s=amni_gdm_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->state=state;ctx->state_changes++;return 1;
}
int amni_gdm_close(amni_gdm_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_gdm_sess_t* s=amni_gdm_find(ctx,id);
    if(!s){ctx->rejected_unknown_session++;return 0;}
    s->in_use=0u;ctx->closes++;return 1;
}
uint32_t amni_gdm_active(const amni_gdm_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GDM_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
