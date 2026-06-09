#include <string.h>
#include "amni_core/crash.h"
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_crash_init(amni_crash_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
    ctx->generation_seq=1u;
}
uint32_t amni_crash_record(amni_crash_ctx_t* ctx, uint32_t pid, const char* proc_name, uint32_t signal, uint64_t fault_addr, uint64_t pc, uint64_t sp, const char* reason, const uint64_t* stack, uint32_t stack_depth){
    if(!ctx||signal==AMNI_CRASH_SIG_NONE||signal>AMNI_CRASH_SIG_PANIC)return 0u;
    amni_crash_record_t* r=&ctx->records[ctx->head];
    memset(r,0,sizeof(*r));
    r->id=ctx->next_id++;
    r->in_use=1u;
    r->pid=pid;
    r->signal=signal;
    r->fault_addr=fault_addr;
    r->pc=pc;
    r->sp=sp;
    r->timestamp_ms=ctx->now_ms;
    r->generation=++ctx->generation_seq;
    copy_str(r->proc_name,proc_name,AMNI_CRASH_NAME_MAX);
    copy_str(r->reason,reason,AMNI_CRASH_REASON_MAX);
    if(stack&&stack_depth){
        uint32_t n=stack_depth>AMNI_CRASH_STACK_MAX?AMNI_CRASH_STACK_MAX:stack_depth;
        for(uint32_t i=0;i<n;i++)r->stack[i]=stack[i];
        r->stack_depth=n;
    }
    ctx->head=(ctx->head+1u)%AMNI_CRASH_MAX;
    if(ctx->count<AMNI_CRASH_MAX)ctx->count++;
    ctx->total_recorded++;
    if(signal==AMNI_CRASH_SIG_SEGV)ctx->segv_count++;
    if(signal==AMNI_CRASH_SIG_PANIC)ctx->panic_count++;
    return r->id;
}
amni_crash_record_t* amni_crash_find(amni_crash_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CRASH_MAX;i++)if(ctx->records[i].in_use&&ctx->records[i].id==id)return &ctx->records[i];
    return 0;
}
uint32_t amni_crash_recent_for_pid(amni_crash_ctx_t* ctx, uint32_t pid, amni_crash_record_t** out, uint32_t max){
    if(!ctx||!out||max==0u)return 0u;
    uint32_t found=0u;
    for(uint32_t k=0;k<AMNI_CRASH_MAX&&found<max;k++){
        uint32_t i=(ctx->head+AMNI_CRASH_MAX-1u-k)%AMNI_CRASH_MAX;
        amni_crash_record_t* r=&ctx->records[i];
        if(r->in_use&&r->pid==pid)out[found++]=r;
    }
    return found;
}
int amni_crash_ack(amni_crash_ctx_t* ctx, uint32_t id){
    amni_crash_record_t* r=amni_crash_find(ctx,id);
    if(!r)return 0;
    r->in_use=0u;
    if(ctx->count>0u)ctx->count--;
    ctx->ack_count++;
    return 1;
}
void amni_crash_advance(amni_crash_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
