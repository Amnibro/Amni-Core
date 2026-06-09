#include <string.h>
#include "amni_core/pam.h"
static void amni_pam_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_pam_len(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_pam_init(amni_pam_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_pam_start(amni_pam_ctx_t* ctx, const char* service, const char* user){
    if(!ctx||!service||!user)return 0u;
    uint32_t sl=amni_pam_len(service);
    if(sl==0u||sl>=AMNI_PAM_SVC_MAX){ctx->rejected_unknown_service++;return 0u;}
    for(uint32_t i=0;i<AMNI_PAM_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_pam_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;
            amni_pam_cpy(s->service,service,AMNI_PAM_SVC_MAX);
            amni_pam_cpy(s->user,user,AMNI_PAM_USER_MAX);
            ctx->starts++;
            return s->id;
        }
    }
    ctx->rejected_stack_full++;
    return 0u;
}
static amni_pam_sess_t* amni_pam_find(amni_pam_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_PAM_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_pam_auth(amni_pam_ctx_t* ctx, uint32_t id, uint32_t result){
    if(!ctx)return 0;
    if(result>AMNI_PAM_RESULT_ERROR){ctx->rejected_bad_result++;return 0;}
    amni_pam_sess_t* s=amni_pam_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->last_result=result;
    if(result==AMNI_PAM_RESULT_SUCCESS){s->auth_ok=1u;ctx->authsuccess++;}
    else if(result==AMNI_PAM_RESULT_DENY){s->auth_ok=0u;ctx->authdeny++;}
    else{s->auth_ok=0u;ctx->autherror++;}
    return 1;
}
int amni_pam_end(amni_pam_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_pam_sess_t* s=amni_pam_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->ends++;return 1;
}
uint32_t amni_pam_active(const amni_pam_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PAM_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
