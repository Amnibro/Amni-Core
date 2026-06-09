#include <string.h>
#include "amni_core/printing.h"
static void cp_str(char* d, const char* s, uint32_t cap){
    if(!s){d[0]='\0';return;}
    uint32_t i=0u;
    for(;i<cap-1u&&s[i];i++)d[i]=s[i];
    d[i]='\0';
}
static int has_control(const uint8_t* data, uint32_t len){
    for(uint32_t i=0;i<len;i++){
        uint8_t b=data[i];
        if(b<0x09u||(b>0x0Du&&b<0x20u))return 1;
    }
    return 0;
}
void amni_print_init(amni_print_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_print_job_t* amni_print_find(amni_print_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_PRINT_JOBS_MAX;i++)if(ctx->jobs[i].in_use&&ctx->jobs[i].id==id)return &ctx->jobs[i];
    return 0;
}
uint32_t amni_print_submit(amni_print_ctx_t* ctx, const char* owner, const char* printer, const uint8_t* data, uint32_t bytes){
    if(!ctx||!data)return 0u;
    if(bytes==0u||bytes>AMNI_PRINT_JOB_BYTES_CAP){ctx->rejected_size++;return 0u;}
    uint32_t sniff=bytes<256u?bytes:256u;
    if(has_control(data,sniff)){ctx->rejected_control_chars++;return 0u;}
    for(uint32_t i=0;i<AMNI_PRINT_JOBS_MAX;i++){
        if(!ctx->jobs[i].in_use){
            amni_print_job_t* j=&ctx->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;
            j->id=ctx->next_id++;
            cp_str(j->owner,owner,AMNI_PRINT_NAME_MAX);
            cp_str(j->printer,printer,AMNI_PRINT_NAME_MAX);
            j->state=AMNI_PRINT_STATE_PENDING;
            j->bytes=bytes;
            j->submitted_at_ms=ctx->now_ms;
            ctx->submitted++;
            return j->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_print_start(amni_print_ctx_t* ctx, uint32_t id){
    amni_print_job_t* j=amni_print_find(ctx,id);
    if(!j||j->state!=AMNI_PRINT_STATE_PENDING)return 0;
    j->state=AMNI_PRINT_STATE_PROCESSING;
    return 1;
}
int amni_print_complete(amni_print_ctx_t* ctx, uint32_t id){
    amni_print_job_t* j=amni_print_find(ctx,id);
    if(!j||j->state!=AMNI_PRINT_STATE_PROCESSING)return 0;
    j->state=AMNI_PRINT_STATE_COMPLETED;
    ctx->completed++;
    return 1;
}
int amni_print_cancel(amni_print_ctx_t* ctx, uint32_t id){
    amni_print_job_t* j=amni_print_find(ctx,id);
    if(!j)return 0;
    if(j->state==AMNI_PRINT_STATE_COMPLETED||j->state==AMNI_PRINT_STATE_CANCELLED)return 0;
    j->state=AMNI_PRINT_STATE_CANCELLED;
    ctx->cancelled++;
    return 1;
}
uint32_t amni_print_pending(const amni_print_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PRINT_JOBS_MAX;i++)if(ctx->jobs[i].in_use&&(ctx->jobs[i].state==AMNI_PRINT_STATE_PENDING||ctx->jobs[i].state==AMNI_PRINT_STATE_PROCESSING))n++;
    return n;
}
