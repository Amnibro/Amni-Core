#include <string.h>
#include "amni_core/timesyncd.h"
static int amni_timesyncd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_timesyncd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_timesyncd_init(amni_timesyncd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->poll_interval=64u;
}
static int amni_timesyncd_find(amni_timesyncd_ctx_t* ctx, const char* host){
    for(uint32_t i=0;i<AMNI_TIMESYNCD_SERVER_MAX;i++)if(ctx->servers[i].in_use&&amni_timesyncd_streq(ctx->servers[i].host,host))return (int)i;
    return -1;
}
int amni_timesyncd_add_server(amni_timesyncd_ctx_t* ctx, const char* host){
    if(!ctx||!host||!host[0])return 0;
    if(amni_timesyncd_find(ctx,host)>=0)return 0;
    for(uint32_t i=0;i<AMNI_TIMESYNCD_SERVER_MAX;i++){
        if(!ctx->servers[i].in_use){
            ctx->servers[i].in_use=1u;
            amni_timesyncd_strcpy(ctx->servers[i].host,host,AMNI_TIMESYNCD_HOST_MAX);
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_timesyncd_remove_server(amni_timesyncd_ctx_t* ctx, const char* host){
    if(!ctx||!host)return 0;
    int idx=amni_timesyncd_find(ctx,host);
    if(idx<0){ctx->rejected_unknown++;return 0;}
    memset(&ctx->servers[idx],0,sizeof(ctx->servers[idx]));
    return 1;
}
int amni_timesyncd_set_poll(amni_timesyncd_ctx_t* ctx, uint32_t secs){
    if(!ctx)return 0;
    if(secs<AMNI_TIMESYNCD_POLL_MIN||secs>AMNI_TIMESYNCD_POLL_MAX){ctx->rejected_bad_poll++;return 0;}
    ctx->poll_interval=secs;
    return 1;
}
int amni_timesyncd_sync(amni_timesyncd_ctx_t* ctx, int64_t offset_ns){
    if(!ctx)return 0;
    if(amni_timesyncd_server_count(ctx)==0u){ctx->rejected_no_server++;ctx->fails++;return 0;}
    ctx->offset_ns=offset_ns;
    ctx->synced=1u;
    ctx->syncs++;
    for(uint32_t i=0;i<AMNI_TIMESYNCD_SERVER_MAX;i++){if(ctx->servers[i].in_use){ctx->active_idx=i;break;}}
    return 1;
}
int amni_timesyncd_is_synced(const amni_timesyncd_ctx_t* ctx){
    if(!ctx)return 0;
    return ctx->synced?1:0;
}
uint32_t amni_timesyncd_server_count(const amni_timesyncd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TIMESYNCD_SERVER_MAX;i++)if(ctx->servers[i].in_use)n++;
    return n;
}
