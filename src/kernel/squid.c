#include <string.h>
#include "amni_core/squid.h"
static void amni_squid_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_squid_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_squid_init(amni_squid_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_squid_acl(amni_squid_ctx_t* ctx, const char* host, uint32_t allow){
    if(!ctx||!host||!host[0])return 0;
    for(uint32_t i=0;i<AMNI_SQUID_ACL_MAX;i++)
        if(ctx->acls[i].in_use&&amni_squid_eq(ctx->acls[i].host,host)){ctx->rejected_dup_acl++;return 0;}
    for(uint32_t i=0;i<AMNI_SQUID_ACL_MAX;i++){
        if(!ctx->acls[i].in_use){
            ctx->acls[i].in_use=1u;ctx->acls[i].allow=allow?1u:0u;
            amni_squid_cpy(ctx->acls[i].host,host,AMNI_SQUID_URL_MAX);
            ctx->acl_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_squid_allowed(const amni_squid_ctx_t* ctx, const char* host){
    for(uint32_t i=0;i<AMNI_SQUID_ACL_MAX;i++)
        if(ctx->acls[i].in_use&&amni_squid_eq(ctx->acls[i].host,host))return ctx->acls[i].allow?1:0;
    return 1;
}
int amni_squid_fetch(amni_squid_ctx_t* ctx, const char* host, const char* url){
    if(!ctx||!host||!url)return 0;
    if(!host[0]||!url[0]){ctx->rejected_empty++;return 0;}
    if(!amni_squid_allowed(ctx,host)){ctx->rejected_acl_denied++;return 0;}
    ctx->requests++;
    for(uint32_t i=0;i<AMNI_SQUID_CACHE_MAX;i++){
        if(ctx->cache[i].in_use&&amni_squid_eq(ctx->cache[i].url,url)){
            ctx->cache[i].hits++;ctx->cache_hits++;return 1;
        }
    }
    for(uint32_t i=0;i<AMNI_SQUID_CACHE_MAX;i++){
        if(!ctx->cache[i].in_use){
            ctx->cache[i].in_use=1u;ctx->cache[i].hits=0u;
            amni_squid_cpy(ctx->cache[i].url,url,AMNI_SQUID_URL_MAX);
            ctx->cache_misses++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
