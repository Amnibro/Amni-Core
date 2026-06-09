#include <string.h>
#include "amni_core/syslog_ring.h"
static void amni_syslog_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_slogring_init(amni_slogring_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
void amni_slogring_advance(amni_slogring_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
int amni_slogring_push(amni_slogring_ctx_t* ctx, uint32_t severity, const char* tag, const char* msg){
    if(!ctx||!tag||!msg)return 0;
    if(severity>7u){ctx->rejected_bad_severity++;return 0;}
    uint32_t slot=(ctx->head+ctx->count)%AMNI_SLOGRING_MAX;
    if(ctx->count>=AMNI_SLOGRING_MAX){
        slot=ctx->head;
        ctx->head=(ctx->head+1u)%AMNI_SLOGRING_MAX;
        ctx->evictions++;
        ctx->count--;
    }
    amni_slogring_entry_t* e=&ctx->entries[slot];
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->severity=severity;
    e->ts_ms=ctx->now_ms;
    amni_syslog_strcpy(e->tag,tag,AMNI_SLOGRING_TAG_MAX);
    amni_syslog_strcpy(e->msg,msg,AMNI_SLOGRING_MSG_MAX);
    ctx->count++;
    ctx->pushes++;
    return 1;
}
const amni_slogring_entry_t* amni_slogring_at(const amni_slogring_ctx_t* ctx, uint32_t pos){
    if(!ctx||pos>=ctx->count)return 0;
    uint32_t idx=(ctx->head+pos)%AMNI_SLOGRING_MAX;
    return &ctx->entries[idx];
}
uint32_t amni_slogring_filter_by_severity(const amni_slogring_ctx_t* ctx, uint32_t max_severity, const amni_slogring_entry_t** out, uint32_t cap){
    if(!ctx||!out||cap==0u)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<ctx->count&&n<cap;i++){
        uint32_t idx=(ctx->head+i)%AMNI_SLOGRING_MAX;
        if(ctx->entries[idx].severity<=max_severity)out[n++]=&ctx->entries[idx];
    }
    return n;
}
void amni_slogring_clear(amni_slogring_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx->entries,0,sizeof(ctx->entries));
    ctx->head=0u;
    ctx->count=0u;
}
