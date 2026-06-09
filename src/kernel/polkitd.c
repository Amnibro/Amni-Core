#include <string.h>
#include "amni_core/polkitd.h"
static void amni_pkd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_pkd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static int amni_pkd_valid(uint32_t r){return r<=AMNI_PKD_RESULT_YES;}
void amni_pkd_init(amni_pkd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_pkd_add(amni_pkd_ctx_t* ctx, const char* user, const char* action, uint32_t result){
    if(!ctx||!user||!action||!user[0])return 0;
    if(!action[0]){ctx->rejected_bad_action++;return 0;}
    if(!amni_pkd_valid(result)){ctx->rejected_bad_action++;return 0;}
    for(uint32_t i=0;i<AMNI_PKD_MAX;i++)
        if(ctx->rules[i].in_use&&amni_pkd_eq(ctx->rules[i].user,user)&&amni_pkd_eq(ctx->rules[i].action,action)){ctx->rejected_dup_rule++;return 0;}
    for(uint32_t i=0;i<AMNI_PKD_MAX;i++){
        if(!ctx->rules[i].in_use){
            amni_pkd_rule_t* r=&ctx->rules[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;r->result=result;
            amni_pkd_cpy(r->user,user,AMNI_PKD_USER_MAX);
            amni_pkd_cpy(r->action,action,AMNI_PKD_ACTION_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_pkd_check(amni_pkd_ctx_t* ctx, const char* user, const char* action, uint32_t authed, uint32_t is_admin){
    if(!ctx||!user||!action)return 0;
    for(uint32_t i=0;i<AMNI_PKD_MAX;i++){
        amni_pkd_rule_t* r=&ctx->rules[i];
        if(!r->in_use)continue;
        if(!amni_pkd_eq(r->user,user)||!amni_pkd_eq(r->action,action))continue;
        if(r->result==AMNI_PKD_RESULT_YES){ctx->allows++;return 1;}
        if(r->result==AMNI_PKD_RESULT_NO){ctx->denies++;return 0;}
        if(r->result==AMNI_PKD_RESULT_AUTH){
            if(!authed){ctx->rejected_not_authed++;return 0;}
            ctx->allows++;return 1;
        }
        if(!authed||!is_admin){ctx->rejected_not_authed++;return 0;}
        ctx->allows++;return 1;
    }
    ctx->denies++;return 0;
}
uint32_t amni_pkd_count(const amni_pkd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PKD_MAX;i++)if(ctx->rules[i].in_use)n++;
    return n;
}
