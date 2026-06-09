#include <string.h>
#include "amni_core/syslog.h"
void amni_syslog_init(amni_syslog_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->min_severity=AMNI_SYSLOG_SEV_DEBUG;
}
void amni_syslog_set_min_severity(amni_syslog_ctx_t* ctx, uint32_t min_sev){
    if(ctx&&min_sev<=AMNI_SYSLOG_SEV_DEBUG)ctx->min_severity=min_sev;
}
int amni_syslog_log(amni_syslog_ctx_t* ctx, uint32_t facility, uint32_t severity, const char* msg){
    if(!ctx||!msg)return 0;
    if(severity>AMNI_SYSLOG_SEV_DEBUG)return 0;
    if(severity>ctx->min_severity){ctx->dropped_filtered++;return 0;}
    amni_syslog_entry_t* e=&ctx->ring[ctx->head];
    if(e->in_use)ctx->dropped_overflow++;
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->severity=severity;
    e->facility=facility;
    e->timestamp_ms=ctx->now_ms;
    uint32_t n=0u;
    while(msg[n]&&n<AMNI_SYSLOG_MSG_MAX-1u){e->msg[n]=msg[n];n++;}
    e->msg[n]='\0';
    e->msg_len=n;
    ctx->head=(ctx->head+1u)%AMNI_SYSLOG_ENTRIES_MAX;
    if(ctx->count<AMNI_SYSLOG_ENTRIES_MAX)ctx->count++;
    ctx->logged++;
    return 1;
}
uint32_t amni_syslog_count(const amni_syslog_ctx_t* ctx){return ctx?ctx->count:0u;}
const amni_syslog_entry_t* amni_syslog_get(const amni_syslog_ctx_t* ctx, uint32_t index){
    if(!ctx||index>=ctx->count)return 0;
    uint32_t pos;
    if(ctx->count<AMNI_SYSLOG_ENTRIES_MAX)pos=index;
    else pos=(ctx->head+index)%AMNI_SYSLOG_ENTRIES_MAX;
    return &ctx->ring[pos];
}
uint32_t amni_syslog_search(const amni_syslog_ctx_t* ctx, uint32_t facility_filter, uint32_t max_severity, uint32_t* out_indices, uint32_t cap){
    if(!ctx||!out_indices||cap==0u)return 0u;
    uint32_t found=0u;
    for(uint32_t i=0;i<ctx->count&&found<cap;i++){
        const amni_syslog_entry_t* e=amni_syslog_get(ctx,i);
        if(!e)continue;
        if(facility_filter!=0xFFFFFFFFu&&e->facility!=facility_filter)continue;
        if(e->severity>max_severity)continue;
        out_indices[found++]=i;
    }
    return found;
}
void amni_syslog_advance(amni_syslog_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
