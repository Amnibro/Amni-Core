#include <string.h>
#include "amni_core/init.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_INIT_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_init_init(amni_init_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_init_service_t* amni_init_find(amni_init_ctx_t* ctx, uint32_t svc_id){
    if(!ctx||svc_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_INIT_MAX_SERVICES;i++)if(ctx->svcs[i].in_use&&ctx->svcs[i].id==svc_id)return &ctx->svcs[i];
    return 0;
}
amni_init_service_t* amni_init_find_name(amni_init_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_INIT_MAX_SERVICES;i++)if(ctx->svcs[i].in_use&&strcmp(ctx->svcs[i].name,name)==0)return &ctx->svcs[i];
    return 0;
}
uint32_t amni_init_register(amni_init_ctx_t* ctx, const char* name, uint32_t kind, amni_init_fn start, amni_init_fn stop, void* arg){
    if(!ctx||!name||!name[0]||!start)return 0u;
    if(kind!=AMNI_INIT_KIND_ONESHOT&&kind!=AMNI_INIT_KIND_GUARDIAN)return 0u;
    if(amni_init_find_name(ctx,name))return 0u;
    for(uint32_t i=0;i<AMNI_INIT_MAX_SERVICES;i++){
        if(ctx->svcs[i].in_use)continue;
        amni_init_service_t* s=&ctx->svcs[i];
        memset(s,0,sizeof(*s));
        s->id=ctx->next_id++;
        s->in_use=1u;
        s->kind=kind;
        s->state=AMNI_INIT_STATE_INACTIVE;
        copy_name(s->name,name);
        s->start=start;
        s->stop=stop;
        s->arg=arg;
        ctx->svc_count++;
        return s->id;
    }
    return 0u;
}
int amni_init_add_dep(amni_init_ctx_t* ctx, uint32_t svc_id, uint32_t dep_id){
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    if(!s||!amni_init_find(ctx,dep_id)||svc_id==dep_id)return 0;
    if(s->dep_count>=AMNI_INIT_MAX_DEPS)return 0;
    for(uint32_t i=0;i<s->dep_count;i++)if(s->deps[i]==dep_id)return 0;
    s->deps[s->dep_count++]=dep_id;
    return 1;
}
static int deps_satisfied(amni_init_ctx_t* ctx, amni_init_service_t* s){
    for(uint32_t i=0;i<s->dep_count;i++){
        amni_init_service_t* d=amni_init_find(ctx,s->deps[i]);
        if(!d)return 0;
        if(d->kind==AMNI_INIT_KIND_GUARDIAN&&d->state!=AMNI_INIT_STATE_RUNNING)return 0;
        if(d->kind==AMNI_INIT_KIND_ONESHOT&&d->state!=AMNI_INIT_STATE_FINISHED)return 0;
    }
    return 1;
}
int amni_init_start(amni_init_ctx_t* ctx, uint32_t svc_id){
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    if(!s)return 0;
    if(s->state==AMNI_INIT_STATE_RUNNING||s->state==AMNI_INIT_STATE_STARTING)return 1;
    if(!deps_satisfied(ctx,s))return 0;
    if(s->respawn_window_start_ms==0u||ctx->now_ms-s->respawn_window_start_ms>AMNI_INIT_RESPAWN_WINDOW_MS){
        s->respawn_window_start_ms=ctx->now_ms;
        s->respawn_count=0u;
    }
    if(s->respawn_count>=AMNI_INIT_RESPAWN_MAX){
        s->state=AMNI_INIT_STATE_FAILED;
        s->failures++;
        ctx->failures_total++;
        return 0;
    }
    s->state=AMNI_INIT_STATE_STARTING;
    s->last_start_ms=ctx->now_ms;
    int rc=s->start(s->arg);
    s->starts++;
    ctx->starts_total++;
    s->respawn_count++;
    if(rc!=0){
        s->state=AMNI_INIT_STATE_FAILED;
        s->failures++;
        ctx->failures_total++;
        s->last_exit=rc;
        return 0;
    }
    s->state=(s->kind==AMNI_INIT_KIND_GUARDIAN)?AMNI_INIT_STATE_RUNNING:AMNI_INIT_STATE_FINISHED;
    return 1;
}
int amni_init_stop(amni_init_ctx_t* ctx, uint32_t svc_id){
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    if(!s)return 0;
    if(s->state==AMNI_INIT_STATE_INACTIVE||s->state==AMNI_INIT_STATE_FINISHED)return 1;
    s->state=AMNI_INIT_STATE_STOPPING;
    int rc=s->stop?s->stop(s->arg):0;
    s->state=AMNI_INIT_STATE_INACTIVE;
    s->last_exit=rc;
    return 1;
}
int amni_init_restart(amni_init_ctx_t* ctx, uint32_t svc_id){
    if(!amni_init_stop(ctx,svc_id))return 0;
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    if(s)s->restarts++;
    return amni_init_start(ctx,svc_id);
}
int amni_init_handle_exit(amni_init_ctx_t* ctx, uint32_t svc_id, int exit_code){
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    if(!s)return 0;
    s->last_exit=exit_code;
    if(s->kind==AMNI_INIT_KIND_GUARDIAN&&exit_code!=0){
        s->failures++;
        ctx->failures_total++;
        return amni_init_start(ctx,svc_id);
    }
    s->state=(exit_code==0)?AMNI_INIT_STATE_FINISHED:AMNI_INIT_STATE_FAILED;
    return 1;
}
void amni_init_advance(amni_init_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
uint32_t amni_init_state(amni_init_ctx_t* ctx, uint32_t svc_id){
    amni_init_service_t* s=amni_init_find(ctx,svc_id);
    return s?s->state:AMNI_INIT_STATE_INACTIVE;
}
