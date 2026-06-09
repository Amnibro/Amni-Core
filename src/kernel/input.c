#include <string.h>
#include "amni_core/input.h"
void amni_input_init(amni_input_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_input_push(amni_input_ctx_t* ctx, const amni_input_event_t* ev){
    if(!ctx||!ev)return 0;
    if(ctx->count>=AMNI_INPUT_QUEUE_SIZE){ctx->drops++;return 0;}
    ctx->ring[ctx->tail]=*ev;
    ctx->tail=(ctx->tail+1u)%AMNI_INPUT_QUEUE_SIZE;
    ctx->count++;
    ctx->pushed++;
    return 1;
}
int amni_input_pop(amni_input_ctx_t* ctx, amni_input_event_t* out){
    if(!ctx||!out||ctx->count==0u)return 0;
    *out=ctx->ring[ctx->head];
    ctx->head=(ctx->head+1u)%AMNI_INPUT_QUEUE_SIZE;
    ctx->count--;
    ctx->popped++;
    return 1;
}
int amni_input_peek(const amni_input_ctx_t* ctx, amni_input_event_t* out){
    if(!ctx||!out||ctx->count==0u)return 0;
    *out=ctx->ring[ctx->head];
    return 1;
}
uint32_t amni_input_pending(const amni_input_ctx_t* ctx){
    return ctx?ctx->count:0u;
}
