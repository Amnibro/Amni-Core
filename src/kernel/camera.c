#include <string.h>
#include "amni_core/camera.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_CAMERA_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_camera_init(amni_camera_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_camera_t* amni_camera_find(amni_camera_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CAMERA_MAX;i++)if(ctx->cams[i].in_use&&ctx->cams[i].id==id)return &ctx->cams[i];
    return 0;
}
uint32_t amni_camera_attach(amni_camera_ctx_t* ctx, const char* name, uint32_t formats){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_CAMERA_MAX;i++){
        if(!ctx->cams[i].in_use){
            amni_camera_t* c=&ctx->cams[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;
            c->id=ctx->next_id++;
            copy_name(c->name,name);
            c->formats_supported=formats;
            return c->id;
        }
    }
    return 0u;
}
int amni_camera_start(amni_camera_ctx_t* ctx, uint32_t id){
    amni_camera_t* c=amni_camera_find(ctx,id);
    if(!c)return 0;
    c->streaming=1u;
    return 1;
}
int amni_camera_stop(amni_camera_ctx_t* ctx, uint32_t id){
    amni_camera_t* c=amni_camera_find(ctx,id);
    if(!c)return 0;
    c->streaming=0u;
    return 1;
}
int amni_camera_push_frame(amni_camera_ctx_t* ctx, uint32_t id, uint32_t format, uint32_t w, uint32_t h, uint32_t len){
    if(!ctx)return 0;
    if(format!=AMNI_CAMERA_FMT_MJPEG&&format!=AMNI_CAMERA_FMT_YUYV){ctx->rejected_format++;return 0;}
    if(len==0u||len>AMNI_CAMERA_FRAME_MAX_BYTES){ctx->rejected_size++;return 0;}
    amni_camera_t* c=amni_camera_find(ctx,id);
    if(!c||!c->streaming)return 0;
    if((c->formats_supported&(1u<<format))==0u){ctx->rejected_format++;return 0;}
    amni_camera_frame_meta_t* f=&c->queue[c->head];
    if(f->in_use)c->dropped_frames++;
    memset(f,0,sizeof(*f));
    f->in_use=1u;
    f->format=format;
    f->width=w;
    f->height=h;
    f->len=len;
    f->timestamp_ms=ctx->now_ms;
    c->head=(c->head+1u)%AMNI_CAMERA_FRAME_QUEUE;
    if(c->count<AMNI_CAMERA_FRAME_QUEUE)c->count++;
    c->frames_captured++;
    return 1;
}
uint32_t amni_camera_pending(amni_camera_ctx_t* ctx, uint32_t id){
    amni_camera_t* c=amni_camera_find(ctx,id);
    return c?c->count:0u;
}
void amni_camera_advance(amni_camera_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
