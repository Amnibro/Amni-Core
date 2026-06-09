#include <string.h>
#include "amni_core/notification.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static amni_notif_source_t* source_for(amni_notif_ctx_t* ctx, const char* name){
    amni_notif_source_t* empty=0;
    for(uint32_t i=0;i<AMNI_NOTIF_SOURCES_MAX;i++){
        amni_notif_source_t* s=&ctx->sources[i];
        if(s->in_use&&sceq(s->name,name))return s;
        if(!s->in_use&&!empty)empty=s;
    }
    if(!empty)return 0;
    memset(empty,0,sizeof(*empty));
    copy_str(empty->name,name,AMNI_NOTIF_SOURCE_MAX);
    empty->in_use=1u;
    empty->window_start_ms=ctx->now_ms;
    return empty;
}
static int rate_check(amni_notif_ctx_t* ctx, amni_notif_source_t* s){
    if(ctx->now_ms-s->window_start_ms>=1000ull){
        s->window_start_ms=ctx->now_ms;
        s->posts_in_window=0u;
    }
    if(s->posts_in_window>=AMNI_NOTIF_RATE_LIMIT){
        s->dropped_rate++;
        ctx->dropped_rate++;
        return 0;
    }
    s->posts_in_window++;
    s->total_posts++;
    return 1;
}
static uint32_t drop_oldest_lowest(amni_notif_ctx_t* ctx, uint32_t incoming_prio){
    uint32_t victim=AMNI_NOTIF_MAX;
    uint32_t victim_prio=incoming_prio;
    uint64_t victim_age=0ull;
    for(uint32_t i=0;i<AMNI_NOTIF_MAX;i++){
        amni_notif_t* n=&ctx->items[i];
        if(!n->in_use)continue;
        if(n->priority<victim_prio||(n->priority==victim_prio&&(victim==AMNI_NOTIF_MAX||n->created_ms<ctx->items[victim].created_ms))){
            if(n->priority<victim_prio){victim=i;victim_prio=n->priority;victim_age=n->created_ms;}
            else if(n->created_ms<victim_age||victim==AMNI_NOTIF_MAX){victim=i;victim_age=n->created_ms;}
        }
    }
    return victim;
}
void amni_notif_init(amni_notif_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_notif_post(amni_notif_ctx_t* ctx, const char* source, const char* title, const char* body, uint32_t priority, uint64_t ttl_ms){
    if(!ctx||!source||!source[0]||!title||!title[0]){if(ctx)ctx->dropped_empty++;return 0u;}
    if(priority>AMNI_NOTIF_PRIO_CRITICAL)priority=AMNI_NOTIF_PRIO_CRITICAL;
    amni_notif_source_t* s=source_for(ctx,source);
    if(!s){ctx->dropped_overflow++;return 0u;}
    if(!rate_check(ctx,s))return 0u;
    uint32_t slot=AMNI_NOTIF_MAX;
    for(uint32_t i=0;i<AMNI_NOTIF_MAX;i++)if(!ctx->items[i].in_use){slot=i;break;}
    if(slot==AMNI_NOTIF_MAX){
        slot=drop_oldest_lowest(ctx,priority);
        if(slot==AMNI_NOTIF_MAX){ctx->dropped_overflow++;return 0u;}
        ctx->dropped_overflow++;
    }
    amni_notif_t* n=&ctx->items[slot];
    memset(n,0,sizeof(*n));
    n->id=ctx->next_id++;
    n->in_use=1u;
    n->priority=priority;
    n->state=AMNI_NOTIF_STATE_PENDING;
    n->created_ms=ctx->now_ms;
    n->expires_ms=ttl_ms?ctx->now_ms+ttl_ms:0ull;
    copy_str(n->title,title,AMNI_NOTIF_TITLE_MAX);
    copy_str(n->body,body,AMNI_NOTIF_BODY_MAX);
    copy_str(n->source,source,AMNI_NOTIF_SOURCE_MAX);
    if(ctx->count<AMNI_NOTIF_MAX)ctx->count++;
    ctx->total_posted++;
    return n->id;
}
amni_notif_t* amni_notif_find(amni_notif_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_NOTIF_MAX;i++)if(ctx->items[i].in_use&&ctx->items[i].id==id)return &ctx->items[i];
    return 0;
}
int amni_notif_mark_shown(amni_notif_ctx_t* ctx, uint32_t id){
    amni_notif_t* n=amni_notif_find(ctx,id);
    if(!n||n->state!=AMNI_NOTIF_STATE_PENDING)return 0;
    n->state=AMNI_NOTIF_STATE_SHOWN;
    ctx->total_shown++;
    return 1;
}
int amni_notif_dismiss(amni_notif_ctx_t* ctx, uint32_t id){
    amni_notif_t* n=amni_notif_find(ctx,id);
    if(!n)return 0;
    n->state=AMNI_NOTIF_STATE_DISMISSED;
    n->in_use=0u;
    if(ctx->count>0u)ctx->count--;
    ctx->total_dismissed++;
    return 1;
}
uint32_t amni_notif_next_pending(amni_notif_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t best=AMNI_NOTIF_MAX;
    for(uint32_t i=0;i<AMNI_NOTIF_MAX;i++){
        amni_notif_t* n=&ctx->items[i];
        if(!n->in_use||n->state!=AMNI_NOTIF_STATE_PENDING)continue;
        if(best==AMNI_NOTIF_MAX||n->priority>ctx->items[best].priority||(n->priority==ctx->items[best].priority&&n->created_ms<ctx->items[best].created_ms))best=i;
    }
    return best==AMNI_NOTIF_MAX?0u:ctx->items[best].id;
}
void amni_notif_advance(amni_notif_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
    for(uint32_t i=0;i<AMNI_NOTIF_MAX;i++){
        amni_notif_t* n=&ctx->items[i];
        if(!n->in_use)continue;
        if(n->expires_ms&&ctx->now_ms>=n->expires_ms){
            n->state=AMNI_NOTIF_STATE_EXPIRED;
            n->in_use=0u;
            if(ctx->count>0u)ctx->count--;
            ctx->total_expired++;
        }
    }
}
uint32_t amni_notif_active_count(const amni_notif_ctx_t* ctx){return ctx?ctx->count:0u;}
