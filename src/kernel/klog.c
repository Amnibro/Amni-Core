#include <string.h>
#include "amni_core/klog.h"
void amni_klog_init(amni_klog_ctx_t* ctx, amni_klog_severity_t threshold){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->threshold=threshold;
}
void amni_klog_set_threshold(amni_klog_ctx_t* ctx, amni_klog_severity_t t){
    if(ctx)ctx->threshold=t;
}
static uint32_t copy_trunc(char* dst, uint32_t cap, const char* src){
    if(cap==0u)return 0u;
    uint32_t i=0u;
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
    return i;
}
int amni_klog_write(amni_klog_ctx_t* ctx, uint64_t time_ms, amni_klog_severity_t sev, uint16_t subsys, const char* msg){
    if(!ctx||!msg)return 0;
    if(sev<ctx->threshold){ctx->drops++;return 0;}
    amni_klog_entry_t* e=&ctx->ring[ctx->head];
    e->time_ms=time_ms;
    e->severity=sev;
    e->subsys=subsys;
    copy_trunc(e->msg,AMNI_KLOG_MSG_BYTES,msg);
    ctx->head=(ctx->head+1u)%AMNI_KLOG_MAX_ENTRIES;
    if(ctx->count<AMNI_KLOG_MAX_ENTRIES)ctx->count++;
    else ctx->drops++;
    ctx->total_writes++;
    return 1;
}
uint32_t amni_klog_read(const amni_klog_ctx_t* ctx, uint32_t start, uint32_t max, amni_klog_entry_t* out){
    if(!ctx||!out||ctx->count==0u||max==0u)return 0u;
    uint32_t take=(start+max>ctx->count)?(ctx->count-start):max;
    if(start>=ctx->count)return 0u;
    uint32_t base=(ctx->count<AMNI_KLOG_MAX_ENTRIES)?0u:ctx->head;
    for(uint32_t i=0;i<take;i++){
        uint32_t idx=(base+start+i)%AMNI_KLOG_MAX_ENTRIES;
        out[i]=ctx->ring[idx];
    }
    return take;
}
const char* amni_klog_severity_name(amni_klog_severity_t s){
    switch(s){
    case AMNI_KLOG_DEBUG:return "DEBUG";
    case AMNI_KLOG_INFO:return "INFO";
    case AMNI_KLOG_WARN:return "WARN";
    case AMNI_KLOG_ERROR:return "ERROR";
    case AMNI_KLOG_PANIC:return "PANIC";
    default:return "?";
    }
}
