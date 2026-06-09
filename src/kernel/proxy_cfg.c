#include <string.h>
#include "amni_core/proxy_cfg.h"
static int amni_proxy_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_proxy_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_proxy_init(amni_proxy_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_proxy_set(amni_proxy_ctx_t* ctx, amni_proxy_kind_t kind, const char* host, uint16_t port){
    if(!ctx)return 0;
    if(kind!=AMNI_PROXY_NONE&&(!host||!host[0])){ctx->rejected_no_host++;return 0;}
    if(kind!=AMNI_PROXY_NONE&&port==0u){ctx->rejected_bad_port++;return 0;}
    ctx->kind=kind;
    if(host)amni_proxy_strcpy(ctx->host,host,AMNI_PROXY_HOST_MAX);
    else ctx->host[0]=0;
    ctx->port=port;
    return 1;
}
int amni_proxy_enable(amni_proxy_ctx_t* ctx, int enabled){
    if(!ctx)return 0;
    if(enabled&&(ctx->kind==AMNI_PROXY_NONE||!ctx->host[0])){ctx->rejected_no_host++;return 0;}
    ctx->enabled=enabled?1u:0u;
    return 1;
}
int amni_proxy_add_bypass(amni_proxy_ctx_t* ctx, const char* host){
    if(!ctx||!host||!host[0])return 0;
    for(uint32_t i=0;i<ctx->bypass_count;i++)if(amni_proxy_streq(ctx->bypass[i],host)){ctx->rejected_dup_bypass++;return 0;}
    if(ctx->bypass_count>=AMNI_PROXY_BYPASS_MAX)return 0;
    amni_proxy_strcpy(ctx->bypass[ctx->bypass_count],host,AMNI_PROXY_BYPASS_ENTRY_MAX);
    ctx->bypass_count++;
    return 1;
}
int amni_proxy_should_bypass(const amni_proxy_ctx_t* ctx, const char* host){
    if(!ctx||!host)return 0;
    for(uint32_t i=0;i<ctx->bypass_count;i++)if(amni_proxy_streq(ctx->bypass[i],host))return 1;
    return 0;
}
