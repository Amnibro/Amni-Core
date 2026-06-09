#include <string.h>
#include "amni_core/audio_session.h"
static void amni_ausess_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_ausess_init(amni_ausess_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_ausess_add_sink(amni_ausess_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_AUSESS_SINKS_MAX;i++){
        if(!ctx->sinks[i].in_use){
            amni_ausess_sink_t* s=&ctx->sinks[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->id=ctx->next_id++;
            amni_ausess_strcpy(s->name,name,AMNI_AUSESS_NAME_MAX);
            if(ctx->default_sink_id==0u)ctx->default_sink_id=s->id;
            ctx->sink_creates++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_ausess_sink_t* amni_ausess_find_sink(amni_ausess_ctx_t* ctx, uint32_t sink_id){
    for(uint32_t i=0;i<AMNI_AUSESS_SINKS_MAX;i++)if(ctx->sinks[i].in_use&&ctx->sinks[i].id==sink_id)return &ctx->sinks[i];
    return 0;
}
int amni_ausess_set_default_sink(amni_ausess_ctx_t* ctx, uint32_t sink_id){
    if(!ctx)return 0;
    if(!amni_ausess_find_sink(ctx,sink_id)){ctx->rejected_bad_sink++;return 0;}
    ctx->default_sink_id=sink_id;
    return 1;
}
uint32_t amni_ausess_open_stream(amni_ausess_ctx_t* ctx, const char* app, uint32_t sink_id){
    if(!ctx||!app||!app[0])return 0u;
    uint32_t target=sink_id?sink_id:ctx->default_sink_id;
    if(!amni_ausess_find_sink(ctx,target)){ctx->rejected_bad_sink++;return 0u;}
    for(uint32_t i=0;i<AMNI_AUSESS_STREAMS_MAX;i++){
        if(!ctx->streams[i].in_use){
            amni_ausess_stream_t* st=&ctx->streams[i];
            memset(st,0,sizeof(*st));
            st->in_use=1u;
            st->id=ctx->next_id++;
            amni_ausess_strcpy(st->app,app,AMNI_AUSESS_NAME_MAX);
            st->volume=80u;
            st->sink_id=target;
            ctx->stream_creates++;
            return st->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
amni_ausess_stream_t* amni_ausess_find_stream(amni_ausess_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_AUSESS_STREAMS_MAX;i++)if(ctx->streams[i].in_use&&ctx->streams[i].id==id)return &ctx->streams[i];
    return 0;
}
int amni_ausess_set_volume(amni_ausess_ctx_t* ctx, uint32_t stream_id, uint32_t volume){
    amni_ausess_stream_t* st=amni_ausess_find_stream(ctx,stream_id);
    if(!st)return 0;
    if(volume>100u){ctx->rejected_bad_volume++;return 0;}
    st->volume=volume;
    return 1;
}
int amni_ausess_set_mute(amni_ausess_ctx_t* ctx, uint32_t stream_id, int muted){
    amni_ausess_stream_t* st=amni_ausess_find_stream(ctx,stream_id);
    if(!st)return 0;
    st->muted=muted?1u:0u;
    return 1;
}
int amni_ausess_close_stream(amni_ausess_ctx_t* ctx, uint32_t stream_id){
    amni_ausess_stream_t* st=amni_ausess_find_stream(ctx,stream_id);
    if(!st)return 0;
    memset(st,0,sizeof(*st));
    return 1;
}
