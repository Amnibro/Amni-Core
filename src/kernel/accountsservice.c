#include <string.h>
#include "amni_core/accountsservice.h"
static void amni_as_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_as_strlen(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_as_init(amni_as_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_as_user_t* amni_as_find(amni_as_ctx_t* ctx, uint32_t uid){
    for(uint32_t i=0;i<AMNI_AS_MAX;i++)if(ctx->users[i].in_use&&ctx->users[i].uid==uid)return &ctx->users[i];
    return 0;
}
int amni_as_register(amni_as_ctx_t* ctx, uint32_t uid, const char* username, const char* language){
    if(!ctx||!username||!language)return 0;
    if(!username[0]){ctx->rejected_empty_name++;return 0;}
    uint32_t ll=amni_as_strlen(language);
    if(ll<2u||ll>=AMNI_AS_LANG_MAX){ctx->rejected_bad_lang++;return 0;}
    if(amni_as_find(ctx,uid)){ctx->rejected_dup_uid++;return 0;}
    for(uint32_t i=0;i<AMNI_AS_MAX;i++){
        if(!ctx->users[i].in_use){
            amni_as_user_t* u=&ctx->users[i];
            memset(u,0,sizeof(*u));
            u->in_use=1u;u->uid=uid;
            amni_as_strcpy(u->username,username,AMNI_AS_NAME_MAX);
            amni_as_strcpy(u->language,language,AMNI_AS_LANG_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_as_set_icon(amni_as_ctx_t* ctx, uint32_t uid, const char* icon){
    if(!ctx||!icon)return 0;
    amni_as_user_t* u=amni_as_find(ctx,uid);
    if(!u){ctx->rejected_unknown++;return 0;}
    amni_as_strcpy(u->icon,icon,AMNI_AS_ICON_MAX);
    return 1;
}
int amni_as_open_session(amni_as_ctx_t* ctx, uint32_t uid){
    if(!ctx)return 0;
    amni_as_user_t* u=amni_as_find(ctx,uid);
    if(!u){ctx->rejected_unknown++;return 0;}
    u->session_count++;ctx->session_opens++;return 1;
}
int amni_as_close_session(amni_as_ctx_t* ctx, uint32_t uid){
    if(!ctx)return 0;
    amni_as_user_t* u=amni_as_find(ctx,uid);
    if(!u){ctx->rejected_unknown++;return 0;}
    if(u->session_count>0u)u->session_count--;
    ctx->session_closes++;return 1;
}
uint32_t amni_as_count(const amni_as_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_AS_MAX;i++)if(ctx->users[i].in_use)n++;
    return n;
}
