#include <string.h>
#include "amni_core/env_vars.h"
static int amni_env_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_env_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_env_init(amni_env_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_env_var_t* amni_env_find(amni_env_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++)if(ctx->vars[i].in_use&&amni_env_streq(ctx->vars[i].name,name))return &ctx->vars[i];
    return 0;
}
int amni_env_set(amni_env_ctx_t* ctx, const char* name, const char* value, int exported){
    if(!ctx||!value)return 0;
    if(!name||!name[0]){ctx->rejected_empty_name++;return 0;}
    amni_env_var_t* ex=amni_env_find(ctx,name);
    if(ex){
        amni_env_strcpy(ex->value,value,AMNI_ENV_VALUE_MAX);
        ex->exported=exported?1u:0u;
        ctx->sets++;
        return 1;
    }
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++){
        if(!ctx->vars[i].in_use){
            amni_env_var_t* v=&ctx->vars[i];
            memset(v,0,sizeof(*v));
            v->in_use=1u;
            amni_env_strcpy(v->name,name,AMNI_ENV_NAME_MAX);
            amni_env_strcpy(v->value,value,AMNI_ENV_VALUE_MAX);
            v->exported=exported?1u:0u;
            ctx->sets++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_env_unset(amni_env_ctx_t* ctx, const char* name){
    amni_env_var_t* v=amni_env_find(ctx,name);
    if(!v){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(v,0,sizeof(*v));
    ctx->unsets++;
    return 1;
}
const char* amni_env_get(const amni_env_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++)if(ctx->vars[i].in_use&&amni_env_streq(ctx->vars[i].name,name))return ctx->vars[i].value;
    return 0;
}
uint32_t amni_env_count(const amni_env_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++)if(ctx->vars[i].in_use)n++;
    return n;
}
uint32_t amni_env_exported_count(const amni_env_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++)if(ctx->vars[i].in_use&&ctx->vars[i].exported)n++;
    return n;
}
