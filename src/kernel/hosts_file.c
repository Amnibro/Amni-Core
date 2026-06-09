#include <string.h>
#include "amni_core/hosts_file.h"
static int amni_hosts_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_hosts_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_hosts_init(amni_hosts_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_hosts_entry_t* amni_hosts_find(amni_hosts_ctx_t* ctx, const char* hostname){
    if(!ctx||!hostname)return 0;
    for(uint32_t i=0;i<AMNI_HOSTS_MAX;i++)if(ctx->entries[i].in_use&&amni_hosts_streq(ctx->entries[i].hostname,hostname))return &ctx->entries[i];
    return 0;
}
int amni_hosts_add(amni_hosts_ctx_t* ctx, const char* hostname, uint32_t ipv4){
    if(!ctx||!hostname||!hostname[0]||ipv4==0u)return 0;
    if(amni_hosts_find(ctx,hostname)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_HOSTS_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_hosts_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            amni_hosts_strcpy(e->hostname,hostname,AMNI_HOSTS_NAME_MAX);
            e->ipv4=ipv4;
            ctx->adds++;
            return 1;
        }
    }
    return 0;
}
int amni_hosts_remove(amni_hosts_ctx_t* ctx, const char* hostname){
    amni_hosts_entry_t* e=amni_hosts_find(ctx,hostname);
    if(!e)return 0;
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
uint32_t amni_hosts_resolve(amni_hosts_ctx_t* ctx, const char* hostname){
    if(!ctx||!hostname)return 0u;
    ctx->resolves++;
    amni_hosts_entry_t* e=amni_hosts_find(ctx,hostname);
    if(!e)return 0u;
    ctx->resolve_hits++;
    return e->ipv4;
}
uint32_t amni_hosts_count(const amni_hosts_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_HOSTS_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
