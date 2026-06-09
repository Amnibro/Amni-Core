#include <string.h>
#include "amni_core/tracepoint.h"
#include "amni_core/entropy.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_TRACE_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_trace_init(amni_trace_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
    ctx->cat_mask=AMNI_TRACE_CAT_ALL;
}
void amni_trace_enable(amni_trace_ctx_t* ctx, uint32_t cat_mask){
    if(!ctx)return;
    ctx->enabled=1u;
    ctx->cat_mask=cat_mask?cat_mask:AMNI_TRACE_CAT_ALL;
}
void amni_trace_disable(amni_trace_ctx_t* ctx){
    if(!ctx)return;
    ctx->enabled=0u;
}
uint32_t amni_trace_register(amni_trace_ctx_t* ctx, const char* name, uint32_t cat){
    if(!ctx||!name||ctx->point_count>=AMNI_TRACE_MAX||cat==0u)return 0u;
    for(uint32_t i=0;i<AMNI_TRACE_MAX;i++){
        if(ctx->points[i].in_use)continue;
        amni_trace_point_t* tp=&ctx->points[i];
        memset(tp,0,sizeof(*tp));
        tp->id=ctx->next_id++;
        tp->in_use=1u;
        tp->cat=cat;
        copy_name(tp->name,name);
        ctx->point_count++;
        return tp->id;
    }
    return 0u;
}
amni_trace_point_t* amni_trace_find(amni_trace_ctx_t* ctx, uint32_t tp_id){
    if(!ctx||tp_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_TRACE_MAX;i++)if(ctx->points[i].in_use&&ctx->points[i].id==tp_id)return &ctx->points[i];
    return 0;
}
int amni_trace_emit(amni_trace_ctx_t* ctx, uint32_t tp_id, uint64_t a, uint64_t b, uint64_t c){
    if(!ctx||!ctx->enabled)return 0;
    amni_trace_point_t* tp=amni_trace_find(ctx,tp_id);
    if(!tp)return 0;
    if((tp->cat&ctx->cat_mask)==0u)return 0;
    uint32_t next=(ctx->head+1u)%AMNI_TRACE_RING;
    if(next==ctx->tail){ctx->dropped++;tp->drops++;return 0;}
    amni_trace_event_t* e=&ctx->ring[ctx->head];
    e->tsc=amni_entropy_tsc();
    e->tp_id=tp_id;
    e->cat=tp->cat;
    e->a=a;
    e->b=b;
    e->c=c;
    e->cpu=0u;
    e->seq=ctx->seq++;
    ctx->head=next;
    ctx->emitted++;
    tp->hits++;
    return 1;
}
int amni_trace_pop(amni_trace_ctx_t* ctx, amni_trace_event_t* out){
    if(!ctx||!out||ctx->head==ctx->tail)return 0;
    *out=ctx->ring[ctx->tail];
    ctx->tail=(ctx->tail+1u)%AMNI_TRACE_RING;
    return 1;
}
uint32_t amni_trace_count(const amni_trace_ctx_t* ctx){
    if(!ctx)return 0u;
    return (ctx->head>=ctx->tail)?(ctx->head-ctx->tail):(AMNI_TRACE_RING-(ctx->tail-ctx->head));
}
