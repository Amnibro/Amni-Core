#include <string.h>
#include "amni_core/a2dp.h"
void amni_a2dp_init(amni_a2dp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_a2dp_stream_t* amni_a2dp_find(amni_a2dp_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_A2DP_STREAMS_MAX;i++)if(ctx->streams[i].in_use&&ctx->streams[i].id==id)return &ctx->streams[i];
    return 0;
}
uint32_t amni_a2dp_open(amni_a2dp_ctx_t* ctx, const amni_bt_ctx_t* bt, const uint8_t addr[6], uint32_t codec, uint32_t sr){
    if(!ctx||!bt||!addr)return 0u;
    if(codec!=AMNI_A2DP_CODEC_SBC){ctx->rejected_codec++;return 0u;}
    if(!amni_bt_is_paired(bt,addr)){ctx->rejected_unpaired++;return 0u;}
    for(uint32_t i=0;i<AMNI_A2DP_STREAMS_MAX;i++){
        if(!ctx->streams[i].in_use){
            amni_a2dp_stream_t* s=&ctx->streams[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;
            s->id=ctx->next_id++;
            memcpy(s->addr,addr,6);
            s->codec=codec;
            s->sample_rate_hz=sr;
            s->volume=50u;
            s->state=AMNI_A2DP_STATE_CONFIGURED;
            return s->id;
        }
    }
    return 0u;
}
int amni_a2dp_start(amni_a2dp_ctx_t* ctx, uint32_t id){
    amni_a2dp_stream_t* s=amni_a2dp_find(ctx,id);
    if(!s){if(ctx)ctx->rejected_state++;return 0;}
    if(s->state!=AMNI_A2DP_STATE_CONFIGURED){ctx->rejected_state++;return 0;}
    s->state=AMNI_A2DP_STATE_STREAMING;
    return 1;
}
int amni_a2dp_stop(amni_a2dp_ctx_t* ctx, uint32_t id){
    amni_a2dp_stream_t* s=amni_a2dp_find(ctx,id);
    if(!s){if(ctx)ctx->rejected_state++;return 0;}
    if(s->state!=AMNI_A2DP_STATE_STREAMING){ctx->rejected_state++;return 0;}
    s->state=AMNI_A2DP_STATE_CONFIGURED;
    return 1;
}
int amni_a2dp_set_volume(amni_a2dp_ctx_t* ctx, uint32_t id, uint32_t v){
    amni_a2dp_stream_t* s=amni_a2dp_find(ctx,id);
    if(!s)return 0;
    if(v>100u){ctx->rejected_volume++;return 0;}
    s->volume=v;
    return 1;
}
int amni_a2dp_push(amni_a2dp_ctx_t* ctx, uint32_t id, uint32_t frames, uint32_t bytes){
    amni_a2dp_stream_t* s=amni_a2dp_find(ctx,id);
    if(!s){if(ctx)ctx->rejected_state++;return 0;}
    if(s->state!=AMNI_A2DP_STATE_STREAMING){ctx->rejected_state++;return 0;}
    s->frames_sent+=frames;
    s->bytes_sent+=bytes;
    return 1;
}
int amni_a2dp_close(amni_a2dp_ctx_t* ctx, uint32_t id){
    amni_a2dp_stream_t* s=amni_a2dp_find(ctx,id);
    if(!s)return 0;
    memset(s,0,sizeof(*s));
    return 1;
}
