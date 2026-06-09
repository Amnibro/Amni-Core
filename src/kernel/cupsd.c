#include <string.h>
#include "amni_core/cupsd.h"
static int amni_cupsd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_cupsd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_cupsd_init(amni_cupsd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_job_id=1u;
}
static amni_cupsd_queue_t* amni_cupsd_find_queue(amni_cupsd_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_CUPSD_QUEUE_MAX;i++)if(ctx->queues[i].in_use&&amni_cupsd_streq(ctx->queues[i].name,name))return &ctx->queues[i];
    return 0;
}
int amni_cupsd_add_queue(amni_cupsd_ctx_t* ctx, const char* name, const char* device_uri){
    if(!ctx||!name||!device_uri||!name[0]||!device_uri[0])return 0;
    if(amni_cupsd_find_queue(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_CUPSD_QUEUE_MAX;i++){
        if(!ctx->queues[i].in_use){
            amni_cupsd_queue_t* q=&ctx->queues[i];
            memset(q,0,sizeof(*q));
            q->in_use=1u;q->enabled=1u;q->accepting=1u;
            amni_cupsd_strcpy(q->name,name,AMNI_CUPSD_NAME_MAX);
            amni_cupsd_strcpy(q->device_uri,device_uri,AMNI_CUPSD_URI_MAX);
            ctx->queue_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_cupsd_enable_queue(amni_cupsd_ctx_t* ctx, const char* name, uint32_t enabled){
    amni_cupsd_queue_t* q=amni_cupsd_find_queue(ctx,name);
    if(!q){if(ctx)ctx->rejected_unknown++;return 0;}
    q->enabled=enabled?1u:0u;q->accepting=q->enabled;
    return 1;
}
uint32_t amni_cupsd_print(amni_cupsd_ctx_t* ctx, const char* queue_name, const char* file, uint64_t bytes){
    if(!ctx||!queue_name||!file)return 0u;
    if(!file[0]){ctx->rejected_empty_file++;return 0u;}
    amni_cupsd_queue_t* q=amni_cupsd_find_queue(ctx,queue_name);
    if(!q){ctx->rejected_unknown++;return 0u;}
    if(!q->enabled||!q->accepting){ctx->rejected_disabled++;return 0u;}
    for(uint32_t i=0;i<AMNI_CUPSD_JOB_MAX;i++){
        if(!q->jobs[i].in_use){
            amni_cupsd_job_t* j=&q->jobs[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->job_id=ctx->next_job_id++;j->state=AMNI_CUPSD_JOB_PENDING;j->bytes=bytes;
            amni_cupsd_strcpy(j->file,file,AMNI_CUPSD_FILE_MAX);
            ctx->prints++;
            return j->job_id;
        }
    }
    ctx->rejected_job_full++;
    return 0u;
}
static amni_cupsd_job_t* amni_cupsd_find_job(amni_cupsd_ctx_t* ctx, uint32_t job_id){
    for(uint32_t i=0;i<AMNI_CUPSD_QUEUE_MAX;i++){
        amni_cupsd_queue_t* q=&ctx->queues[i];
        if(!q->in_use)continue;
        for(uint32_t j=0;j<AMNI_CUPSD_JOB_MAX;j++)if(q->jobs[j].in_use&&q->jobs[j].job_id==job_id)return &q->jobs[j];
    }
    return 0;
}
int amni_cupsd_complete(amni_cupsd_ctx_t* ctx, uint32_t job_id){
    amni_cupsd_job_t* j=amni_cupsd_find_job(ctx,job_id);
    if(!j){if(ctx)ctx->rejected_unknown++;return 0;}
    j->state=AMNI_CUPSD_JOB_COMPLETED;
    ctx->completes++;
    return 1;
}
int amni_cupsd_abort(amni_cupsd_ctx_t* ctx, uint32_t job_id){
    amni_cupsd_job_t* j=amni_cupsd_find_job(ctx,job_id);
    if(!j){if(ctx)ctx->rejected_unknown++;return 0;}
    j->state=AMNI_CUPSD_JOB_ABORTED;
    ctx->aborts++;
    return 1;
}
uint32_t amni_cupsd_queue_count(const amni_cupsd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CUPSD_QUEUE_MAX;i++)if(ctx->queues[i].in_use)n++;
    return n;
}
uint32_t amni_cupsd_pending_count(const amni_cupsd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_CUPSD_QUEUE_MAX;i++){
        const amni_cupsd_queue_t* q=&ctx->queues[i];
        if(!q->in_use)continue;
        for(uint32_t j=0;j<AMNI_CUPSD_JOB_MAX;j++)if(q->jobs[j].in_use&&q->jobs[j].state==AMNI_CUPSD_JOB_PENDING)n++;
    }
    return n;
}
