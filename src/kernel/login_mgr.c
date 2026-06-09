#include <string.h>
#include "amni_core/login_mgr.h"
static int amni_login_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_login_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_login_init(amni_login_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_uid=1000u;
}
amni_login_user_t* amni_login_find_uid(amni_login_ctx_t* ctx, uint32_t uid){
    if(!ctx||uid==0u)return 0;
    for(uint32_t i=0;i<AMNI_LOGIN_USERS_MAX;i++)if(ctx->users[i].in_use&&ctx->users[i].uid==uid)return &ctx->users[i];
    return 0;
}
amni_login_user_t* amni_login_find_name(amni_login_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_LOGIN_USERS_MAX;i++)if(ctx->users[i].in_use&&amni_login_streq(ctx->users[i].name,name))return &ctx->users[i];
    return 0;
}
uint32_t amni_login_register(amni_login_ctx_t* ctx, const char* name, const char* pass){
    if(!ctx||!name||!name[0]||!pass)return 0u;
    if(amni_login_find_name(ctx,name)){ctx->rejected_dup_name++;return 0u;}
    for(uint32_t i=0;i<AMNI_LOGIN_USERS_MAX;i++){
        if(!ctx->users[i].in_use){
            amni_login_user_t* u=&ctx->users[i];
            memset(u,0,sizeof(*u));
            u->in_use=1u;
            u->uid=ctx->next_uid++;
            amni_login_strcpy(u->name,name,AMNI_LOGIN_NAME_MAX);
            amni_login_strcpy(u->pass,pass,AMNI_LOGIN_PASS_MAX);
            u->state=AMNI_LOGIN_STATE_GREETER;
            return u->uid;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_login_authenticate(amni_login_ctx_t* ctx, const char* name, const char* pass){
    amni_login_user_t* u=amni_login_find_name(ctx,name);
    if(!u||!pass)return 0;
    if(u->state==AMNI_LOGIN_STATE_LOCKED){ctx->rejected_locked++;return 0;}
    if(!amni_login_streq(u->pass,pass)){
        u->bad_count++;
        ctx->logins_bad++;
        if(u->bad_count>=AMNI_LOGIN_MAX_BAD){u->state=AMNI_LOGIN_STATE_LOCKED;ctx->lockouts++;}
        return 0;
    }
    u->bad_count=0u;
    u->state=AMNI_LOGIN_STATE_AUTH_OK;
    ctx->logins_ok++;
    return 1;
}
int amni_login_unlock_admin(amni_login_ctx_t* ctx, uint32_t uid){
    amni_login_user_t* u=amni_login_find_uid(ctx,uid);
    if(!u)return 0;
    u->state=AMNI_LOGIN_STATE_GREETER;
    u->bad_count=0u;
    return 1;
}
