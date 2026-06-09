#include <string.h>
#include <stdio.h>
#include "amni_core/user_session.h"
static int amni_usess_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_usess_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_usess_init(amni_usess_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_usess_t* amni_usess_find(amni_usess_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_USESS_MAX;i++)if(ctx->s[i].in_use&&ctx->s[i].id==id)return &ctx->s[i];
    return 0;
}
amni_usess_t* amni_usess_find_uid(amni_usess_ctx_t* ctx, uint32_t uid){
    if(!ctx||uid==0u)return 0;
    for(uint32_t i=0;i<AMNI_USESS_MAX;i++)if(ctx->s[i].in_use&&ctx->s[i].active&&ctx->s[i].uid==uid)return &ctx->s[i];
    return 0;
}
uint32_t amni_usess_open(amni_usess_ctx_t* ctx, uint32_t uid){
    if(!ctx||uid==0u)return 0u;
    if(amni_usess_find_uid(ctx,uid)){ctx->rejected_dup_uid++;return 0u;}
    for(uint32_t i=0;i<AMNI_USESS_MAX;i++){
        if(!ctx->s[i].in_use){
            amni_usess_t* s=&ctx->s[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->active=1u;
            s->id=ctx->next_id++;
            s->uid=uid;
            snprintf(s->xdg_runtime_dir,AMNI_USESS_PATH_MAX,"/run/user/%u",uid);
            snprintf(s->dbus_addr,AMNI_USESS_PATH_MAX,"unix:path=/run/user/%u/bus",uid);
            ctx->opens++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_usess_setenv(amni_usess_ctx_t* ctx, uint32_t id, const char* key, const char* val){
    amni_usess_t* s=amni_usess_find(ctx,id);
    if(!s||!key||!val||!key[0])return 0;
    for(uint32_t i=0;i<s->env_count;i++){
        if(s->env[i].in_use&&amni_usess_streq(s->env[i].key,key)){
            amni_usess_strcpy(s->env[i].val,val,AMNI_USESS_VAL_MAX);
            return 1;
        }
    }
    if(s->env_count>=AMNI_USESS_ENV_MAX){ctx->rejected_env_full++;return 0;}
    amni_usess_env_t* e=&s->env[s->env_count++];
    e->in_use=1u;
    amni_usess_strcpy(e->key,key,AMNI_USESS_KEY_MAX);
    amni_usess_strcpy(e->val,val,AMNI_USESS_VAL_MAX);
    return 1;
}
const char* amni_usess_getenv(amni_usess_ctx_t* ctx, uint32_t id, const char* key){
    amni_usess_t* s=amni_usess_find(ctx,id);
    if(!s||!key)return 0;
    for(uint32_t i=0;i<s->env_count;i++)if(s->env[i].in_use&&amni_usess_streq(s->env[i].key,key))return s->env[i].val;
    return 0;
}
int amni_usess_close(amni_usess_ctx_t* ctx, uint32_t id){
    amni_usess_t* s=amni_usess_find(ctx,id);
    if(!s||!s->active)return 0;
    s->active=0u;
    s->xdg_runtime_dir[0]=0;
    s->dbus_addr[0]=0;
    s->env_count=0u;
    memset(s->env,0,sizeof(s->env));
    ctx->closes++;
    s->in_use=0u;
    return 1;
}
