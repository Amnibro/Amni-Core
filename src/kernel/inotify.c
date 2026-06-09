#include <string.h>
#include "amni_core/inotify.h"
static int path_ok(const char* p){
    if(!p||!p[0])return 0;
    uint32_t i=0u;
    for(;p[i]&&i<AMNI_INOTIFY_PATH_MAX;i++){}
    return i>0u&&i<AMNI_INOTIFY_PATH_MAX;
}
static int path_match(const char* watch, const char* evt){
    uint32_t i=0u;
    while(watch[i]){
        if(watch[i]!=evt[i])return 0;
        i++;
    }
    return evt[i]=='\0'||evt[i]=='/';
}
static void copy_path(char* dst, const char* src){
    uint32_t i=0u;
    for(;i<AMNI_INOTIFY_PATH_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_inotify_init(amni_inotify_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_inotify_add_watch(amni_inotify_ctx_t* ctx, const char* path, uint32_t mask){
    if(!ctx||!path_ok(path)){if(ctx)ctx->rejected_path++;return 0u;}
    for(uint32_t i=0;i<AMNI_INOTIFY_WATCHES_MAX;i++){
        if(!ctx->watches[i].in_use){
            amni_inotify_watch_t* w=&ctx->watches[i];
            memset(w,0,sizeof(*w));
            w->in_use=1u;
            w->id=ctx->next_id++;
            copy_path(w->path,path);
            w->mask=mask;
            return w->id;
        }
    }
    return 0u;
}
int amni_inotify_rm_watch(amni_inotify_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_INOTIFY_WATCHES_MAX;i++){
        if(ctx->watches[i].in_use&&ctx->watches[i].id==id){
            memset(&ctx->watches[i],0,sizeof(ctx->watches[i]));
            return 1;
        }
    }
    return 0;
}
int amni_inotify_emit(amni_inotify_ctx_t* ctx, const char* path, uint32_t event_type){
    if(!ctx||!path_ok(path))return 0;
    int emitted=0;
    for(uint32_t i=0;i<AMNI_INOTIFY_WATCHES_MAX;i++){
        amni_inotify_watch_t* w=&ctx->watches[i];
        if(!w->in_use)continue;
        if((w->mask&event_type)==0u)continue;
        if(!path_match(w->path,path))continue;
        amni_inotify_event_t* e=&ctx->events[ctx->head];
        if(e->in_use)ctx->dropped_events++;
        memset(e,0,sizeof(*e));
        e->in_use=1u;
        e->watch_id=w->id;
        e->event_type=event_type;
        e->timestamp_ms=ctx->now_ms;
        copy_path(e->path,path);
        ctx->head=(ctx->head+1u)%AMNI_INOTIFY_EVENTS_MAX;
        if(ctx->count<AMNI_INOTIFY_EVENTS_MAX)ctx->count++;
        w->matches++;
        ctx->total_events++;
        emitted=1;
    }
    return emitted;
}
uint32_t amni_inotify_pending(const amni_inotify_ctx_t* ctx){return ctx?ctx->count:0u;}
const amni_inotify_event_t* amni_inotify_get(const amni_inotify_ctx_t* ctx, uint32_t index){
    if(!ctx||index>=ctx->count)return 0;
    uint32_t pos;
    if(ctx->count<AMNI_INOTIFY_EVENTS_MAX)pos=index;
    else pos=(ctx->head+index)%AMNI_INOTIFY_EVENTS_MAX;
    return &ctx->events[pos];
}
void amni_inotify_advance(amni_inotify_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
