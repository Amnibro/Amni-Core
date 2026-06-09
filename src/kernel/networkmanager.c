#include <string.h>
#include "amni_core/networkmanager.h"
static int amni_nm_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_nm_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_nm_init(amni_nm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_nm_conn_t* amni_nm_find(amni_nm_ctx_t* ctx, const char* uuid){
    if(!ctx||!uuid)return 0;
    for(uint32_t i=0;i<AMNI_NM_MAX;i++)if(ctx->conns[i].in_use&&amni_nm_streq(ctx->conns[i].uuid,uuid))return &ctx->conns[i];
    return 0;
}
int amni_nm_add(amni_nm_ctx_t* ctx, const char* uuid, const char* name, uint32_t type, uint32_t autoconnect){
    if(!ctx||!uuid||!name||!uuid[0]||!name[0])return 0;
    if(type>AMNI_NM_TYPE_BRIDGE){ctx->rejected_bad_type++;return 0;}
    if(amni_nm_find(ctx,uuid)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_NM_MAX;i++){
        if(!ctx->conns[i].in_use){
            amni_nm_conn_t* c=&ctx->conns[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->type=type;c->autoconnect=autoconnect?1u:0u;
            amni_nm_strcpy(c->uuid,uuid,AMNI_NM_UUID_MAX);
            amni_nm_strcpy(c->name,name,AMNI_NM_NAME_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_nm_activate(amni_nm_ctx_t* ctx, const char* uuid){
    amni_nm_conn_t* c=amni_nm_find(ctx,uuid);
    if(!c){if(ctx)ctx->rejected_unknown++;return 0;}
    if(c->active){ctx->rejected_already_active++;return 0;}
    c->active=1u;ctx->activations++;return 1;
}
int amni_nm_deactivate(amni_nm_ctx_t* ctx, const char* uuid){
    amni_nm_conn_t* c=amni_nm_find(ctx,uuid);
    if(!c){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!c->active){ctx->rejected_not_active++;return 0;}
    c->active=0u;ctx->deactivations++;return 1;
}
int amni_nm_remove(amni_nm_ctx_t* ctx, const char* uuid){
    amni_nm_conn_t* c=amni_nm_find(ctx,uuid);
    if(!c){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(c,0,sizeof(*c));return 1;
}
uint32_t amni_nm_active_count(const amni_nm_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NM_MAX;i++)if(ctx->conns[i].in_use&&ctx->conns[i].active)n++;
    return n;
}
uint32_t amni_nm_count(const amni_nm_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NM_MAX;i++)if(ctx->conns[i].in_use)n++;
    return n;
}
