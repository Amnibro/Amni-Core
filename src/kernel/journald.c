#include <string.h>
#include "amni_core/journald.h"
static void amni_journald_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_journald_init(amni_journald_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_cursor=1ull;
}
int amni_journald_write(amni_journald_ctx_t* ctx, uint32_t severity, uint64_t timestamp, uint32_t pid, const char* unit, const char* message){
    if(!ctx||!unit||!message)return 0;
    if(severity>7u){ctx->rejected_bad_severity++;return 0;}
    amni_journald_entry_t* e=&ctx->ring[ctx->tail];
    if(e->in_use)ctx->evictions++;
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->severity=severity;
    e->cursor=ctx->next_cursor++;
    e->timestamp=timestamp;
    e->pid=pid;
    amni_journald_strcpy(e->unit,unit,AMNI_JOURNALD_UNIT_MAX);
    amni_journald_strcpy(e->message,message,AMNI_JOURNALD_MSG_MAX);
    ctx->tail=(ctx->tail+1u)%AMNI_JOURNALD_MAX;
    if(ctx->size<AMNI_JOURNALD_MAX)ctx->size++;
    else ctx->head=(ctx->head+1u)%AMNI_JOURNALD_MAX;
    ctx->writes++;
    return 1;
}
const amni_journald_entry_t* amni_journald_get(const amni_journald_ctx_t* ctx, uint64_t cursor){
    if(!ctx||cursor==0ull)return 0;
    for(uint32_t i=0;i<AMNI_JOURNALD_MAX;i++)if(ctx->ring[i].in_use&&ctx->ring[i].cursor==cursor)return &ctx->ring[i];
    return 0;
}
const amni_journald_entry_t* amni_journald_next(amni_journald_ctx_t* ctx, uint64_t cursor){
    if(!ctx)return 0;
    uint64_t best=0ull;const amni_journald_entry_t* pick=0;
    for(uint32_t i=0;i<AMNI_JOURNALD_MAX;i++){
        const amni_journald_entry_t* e=&ctx->ring[i];
        if(!e->in_use)continue;
        if(e->cursor<=cursor)continue;
        if(best==0ull||e->cursor<best){best=e->cursor;pick=e;}
    }
    return pick;
}
uint32_t amni_journald_count(const amni_journald_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->size;
}
uint64_t amni_journald_head_cursor(const amni_journald_ctx_t* ctx){
    if(!ctx||ctx->size==0u)return 0ull;
    return ctx->ring[ctx->head].cursor;
}
