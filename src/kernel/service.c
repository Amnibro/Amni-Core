#include <string.h>
#include "amni_core/service.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_SERVICE_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static uint64_t backoff_delay(uint32_t fail_count){
    uint64_t d=AMNI_SERVICE_BACKOFF_BASE_MS;
    for(uint32_t i=1;i<fail_count&&d<AMNI_SERVICE_BACKOFF_CAP_MS;i++)d*=2u;
    return d>AMNI_SERVICE_BACKOFF_CAP_MS?AMNI_SERVICE_BACKOFF_CAP_MS:d;
}
void amni_service_init(amni_service_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_service_t* amni_service_find(amni_service_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SERVICE_MAX;i++)if(ctx->svcs[i].in_use&&ctx->svcs[i].id==id)return &ctx->svcs[i];
    return 0;
}
uint32_t amni_service_register(amni_service_ctx_t* ctx, const char* name, uint32_t restart_policy){
    if(!ctx||!name)return 0u;
    if(restart_policy>AMNI_SERVICE_RESTART_ALWAYS)return 0u;
    for(uint32_t i=0;i<AMNI_SERVICE_MAX;i++){
        if(!ctx->svcs[i].in_use){
            amni_service_t* s=&ctx->svcs[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->id=ctx->next_id++;
            copy_name(s->name,name);
            s->restart_policy=restart_policy;
            s->state=AMNI_SERVICE_STATE_STOPPED;
            return s->id;
        }
    }
    return 0u;
}
int amni_service_add_dep(amni_service_ctx_t* ctx, uint32_t id, uint32_t dep_id){
    amni_service_t* s=amni_service_find(ctx,id);
    if(!s||dep_id==0u||dep_id==id)return 0;
    if(!amni_service_find(ctx,dep_id))return 0;
    if(s->dep_count>=AMNI_SERVICE_DEPS_MAX)return 0;
    for(uint32_t i=0;i<s->dep_count;i++)if(s->deps[i]==dep_id)return 1;
    s->deps[s->dep_count++]=dep_id;
    return 1;
}
static int deps_running(amni_service_ctx_t* ctx, const amni_service_t* s){
    for(uint32_t i=0;i<s->dep_count;i++){
        amni_service_t* d=amni_service_find(ctx,s->deps[i]);
        if(!d||d->state!=AMNI_SERVICE_STATE_RUNNING)return 0;
    }
    return 1;
}
int amni_service_start(amni_service_ctx_t* ctx, uint32_t id){
    amni_service_t* s=amni_service_find(ctx,id);
    if(!s||s->state==AMNI_SERVICE_STATE_FAILED_HARD)return 0;
    if(!deps_running(ctx,s))return 0;
    s->state=AMNI_SERVICE_STATE_RUNNING;
    s->starts++;
    return 1;
}
int amni_service_report_exit(amni_service_ctx_t* ctx, uint32_t id, uint32_t success){
    amni_service_t* s=amni_service_find(ctx,id);
    if(!s)return 0;
    if(success&&s->restart_policy!=AMNI_SERVICE_RESTART_ALWAYS){s->state=AMNI_SERVICE_STATE_STOPPED;return 1;}
    s->failures++;
    if(ctx->now_ms-s->burst_window_start_ms>=AMNI_SERVICE_BURST_WINDOW_MS){s->burst_window_start_ms=ctx->now_ms;s->burst_count=0u;}
    s->burst_count++;
    if(s->burst_count>=AMNI_SERVICE_BURST_MAX){s->state=AMNI_SERVICE_STATE_FAILED_HARD;ctx->hard_failures++;return 1;}
    if(s->restart_policy==AMNI_SERVICE_RESTART_NEVER){s->state=AMNI_SERVICE_STATE_STOPPED;return 1;}
    if(s->restart_policy==AMNI_SERVICE_RESTART_ON_FAILURE&&success){s->state=AMNI_SERVICE_STATE_STOPPED;return 1;}
    s->fail_count++;
    s->state=AMNI_SERVICE_STATE_BACKOFF;
    s->next_start_at_ms=ctx->now_ms+backoff_delay(s->fail_count);
    return 1;
}
void amni_service_tick(amni_service_ctx_t* ctx){
    if(!ctx)return;
    for(uint32_t i=0;i<AMNI_SERVICE_MAX;i++){
        amni_service_t* s=&ctx->svcs[i];
        if(!s->in_use)continue;
        if(s->state==AMNI_SERVICE_STATE_BACKOFF&&ctx->now_ms>=s->next_start_at_ms&&deps_running(ctx,s)){
            s->state=AMNI_SERVICE_STATE_RUNNING;
            s->starts++;
            ctx->total_restarts++;
        }
    }
}
void amni_service_advance(amni_service_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
    amni_service_tick(ctx);
}
