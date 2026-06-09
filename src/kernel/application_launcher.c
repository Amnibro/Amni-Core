#include <string.h>
#include "amni_core/application_launcher.h"
static int amni_applaunch_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_applaunch_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_applaunch_init(amni_applaunch_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_applaunch_app_t* amni_applaunch_find(amni_applaunch_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_APPLAUNCH_MAX;i++)if(ctx->apps[i].in_use&&ctx->apps[i].id==id)return &ctx->apps[i];
    return 0;
}
amni_applaunch_app_t* amni_applaunch_find_name(amni_applaunch_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_APPLAUNCH_MAX;i++)if(ctx->apps[i].in_use&&amni_applaunch_streq(ctx->apps[i].name,name))return &ctx->apps[i];
    return 0;
}
uint32_t amni_applaunch_register(amni_applaunch_ctx_t* ctx, const char* name, const char* exec, int terminal){
    if(!ctx||!name||!name[0]||!exec||!exec[0])return 0u;
    for(uint32_t i=0;i<AMNI_APPLAUNCH_MAX;i++){
        if(!ctx->apps[i].in_use){
            amni_applaunch_app_t* a=&ctx->apps[i];
            memset(a,0,sizeof(*a));
            a->in_use=1u;
            a->id=ctx->next_id++;
            amni_applaunch_strcpy(a->name,name,AMNI_APPLAUNCH_NAME_MAX);
            amni_applaunch_strcpy(a->exec,exec,AMNI_APPLAUNCH_EXEC_MAX);
            a->terminal=terminal?1u:0u;
            return a->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_applaunch_set_hidden(amni_applaunch_ctx_t* ctx, uint32_t id, int hidden){
    amni_applaunch_app_t* a=amni_applaunch_find(ctx,id);
    if(!a){if(ctx)ctx->rejected_unknown++;return 0;}
    a->hidden=hidden?1u:0u;
    return 1;
}
int amni_applaunch_launch(amni_applaunch_ctx_t* ctx, uint32_t id){
    amni_applaunch_app_t* a=amni_applaunch_find(ctx,id);
    if(!a){if(ctx)ctx->rejected_unknown++;return 0;}
    if(a->hidden){ctx->rejected_hidden++;return 0;}
    a->launches++;
    ctx->total_launches++;
    return 1;
}
uint32_t amni_applaunch_count_visible(const amni_applaunch_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_APPLAUNCH_MAX;i++)if(ctx->apps[i].in_use&&!ctx->apps[i].hidden)n++;
    return n;
}
