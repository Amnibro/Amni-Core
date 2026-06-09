#include <string.h>
#include "amni_core/pulseaudio_server.h"
static void amni_pas_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_pas_init(amni_pas_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
int amni_pas_add_sink(amni_pas_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz){
    if(!ctx||!name||!name[0]||!rate_hz)return 0;
    if(format>AMNI_PAS_FMT_F32){ctx->rejected_bad_format++;return 0;}
    for(uint32_t i=0;i<AMNI_PAS_SINK_MAX;i++){
        if(!ctx->sinks[i].in_use){
            amni_pas_sink_t* s=&ctx->sinks[i];
            s->in_use=1u;s->format=format;s->rate_hz=rate_hz;
            amni_pas_cpy(s->name,name,AMNI_PAS_NAME_MAX);
            ctx->sink_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_pas_open(amni_pas_ctx_t* ctx, uint32_t sink_idx, const char* client){
    if(!ctx||!client)return 0u;
    if(sink_idx>=AMNI_PAS_SINK_MAX||!ctx->sinks[sink_idx].in_use){ctx->rejected_no_sink++;return 0u;}
    for(uint32_t i=0;i<AMNI_PAS_STREAM_MAX;i++){
        if(!ctx->streams[i].in_use){
            amni_pas_stream_t* st=&ctx->streams[i];
            memset(st,0,sizeof(*st));
            st->in_use=1u;st->id=ctx->next_id++;st->sink_idx=sink_idx;
            amni_pas_cpy(st->client,client,AMNI_PAS_NAME_MAX);
            ctx->stream_opens++;
            return st->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_pas_stream_t* amni_pas_find(amni_pas_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_PAS_STREAM_MAX;i++)if(ctx->streams[i].in_use&&ctx->streams[i].id==id)return &ctx->streams[i];
    return 0;
}
int amni_pas_write(amni_pas_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_pas_stream_t* s=amni_pas_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->bytes_written+=bytes;ctx->writes++;return 1;
}
int amni_pas_close(amni_pas_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_pas_stream_t* s=amni_pas_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->stream_closes++;return 1;
}
