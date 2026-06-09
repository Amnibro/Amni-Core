#include <string.h>
#include "amni_core/polkit_authz.h"
static int amni_polkit_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_polkit_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_polkit_init(amni_polkit_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_polkit_action_register(amni_polkit_ctx_t* ctx, const char* action, amni_polkit_rule_t active, amni_polkit_rule_t inactive, amni_polkit_rule_t any){
    if(!ctx||!action||!action[0])return 0u;
    for(uint32_t i=0;i<AMNI_POLKIT_ACTIONS_MAX;i++){
        if(!ctx->actions[i].in_use){
            amni_polkit_action_t* a=&ctx->actions[i];
            memset(a,0,sizeof(*a));
            a->in_use=1u;
            a->id=ctx->next_id++;
            amni_polkit_strcpy(a->action,action,AMNI_POLKIT_ACTION_MAX);
            a->active=active;
            a->inactive=inactive;
            a->any=any;
            return a->id;
        }
    }
    return 0u;
}
static amni_polkit_result_t amni_polkit_rule_to_result(amni_polkit_rule_t r){
    if(r==AMNI_POLKIT_YES)return AMNI_POLKIT_RESULT_ALLOW;
    if(r==AMNI_POLKIT_AUTH_SELF)return AMNI_POLKIT_RESULT_CHALLENGE_SELF;
    if(r==AMNI_POLKIT_AUTH_ADMIN)return AMNI_POLKIT_RESULT_CHALLENGE_ADMIN;
    return AMNI_POLKIT_RESULT_DENY;
}
amni_polkit_result_t amni_polkit_check(amni_polkit_ctx_t* ctx, const char* action, uint32_t uid, uint32_t is_active_session){
    if(!ctx)return AMNI_POLKIT_RESULT_DENY;
    ctx->checks++;
    if(uid==0u){ctx->allows++;return AMNI_POLKIT_RESULT_ALLOW;}
    amni_polkit_action_t* a=0;
    for(uint32_t i=0;i<AMNI_POLKIT_ACTIONS_MAX;i++)if(ctx->actions[i].in_use&&amni_polkit_streq(ctx->actions[i].action,action)){a=&ctx->actions[i];break;}
    if(!a){ctx->rejected_unknown++;ctx->denies++;return AMNI_POLKIT_RESULT_DENY;}
    amni_polkit_rule_t r=is_active_session?a->active:a->inactive;
    amni_polkit_result_t res=amni_polkit_rule_to_result(r);
    if(res==AMNI_POLKIT_RESULT_ALLOW)ctx->allows++;
    else if(res==AMNI_POLKIT_RESULT_DENY)ctx->denies++;
    else ctx->challenges++;
    return res;
}
