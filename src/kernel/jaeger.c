#include <string.h>
#include "amni_core/jaeger.h"
static void amni_jaeger_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_jaeger_init(amni_jaeger_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_trace=1u;ctx->next_span=1u;}}
uint32_t amni_jaeger_start_trace(amni_jaeger_ctx_t* ctx, const char* service){
    if(!ctx||!service)return 0u;
    for(uint32_t i=0;i<AMNI_JAEGER_TRACE_MAX;i++){
        if(!ctx->traces[i].in_use){
            amni_jaeger_trace_t* t=&ctx->traces[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->id=ctx->next_trace++;
            amni_jaeger_cpy(t->service,service,AMNI_JAEGER_NAME_MAX);
            ctx->trace_starts++;
            return t->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_jaeger_trace_t* amni_jaeger_find_trace(amni_jaeger_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_JAEGER_TRACE_MAX;i++)if(ctx->traces[i].in_use&&ctx->traces[i].id==id)return &ctx->traces[i];
    return 0;
}
static int amni_jaeger_trace_idx(const amni_jaeger_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_JAEGER_TRACE_MAX;i++)if(ctx->traces[i].in_use&&ctx->traces[i].id==id)return (int)i;
    return -1;
}
uint32_t amni_jaeger_start_span(amni_jaeger_ctx_t* ctx, uint32_t trace_id, uint32_t parent_span_id, const char* op){
    if(!ctx||!op)return 0u;
    int ti=amni_jaeger_trace_idx(ctx,trace_id);
    if(ti<0){ctx->rejected_no_trace++;return 0u;}
    for(uint32_t i=0;i<AMNI_JAEGER_SPAN_MAX;i++){
        if(!ctx->spans[i].in_use){
            amni_jaeger_span_t* s=&ctx->spans[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_span++;s->trace_idx=(uint32_t)ti;s->parent_span_id=parent_span_id;
            amni_jaeger_cpy(s->op,op,AMNI_JAEGER_NAME_MAX);
            amni_jaeger_find_trace(ctx,trace_id)->span_count++;
            ctx->span_starts++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_jaeger_end_span(amni_jaeger_ctx_t* ctx, uint32_t span_id, uint64_t duration_us){
    if(!ctx||span_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_JAEGER_SPAN_MAX;i++){
        if(ctx->spans[i].in_use&&ctx->spans[i].id==span_id){
            ctx->spans[i].duration_us=duration_us;ctx->span_ends++;return 1;
        }
    }
    ctx->rejected_unknown_span++;
    return 0;
}
