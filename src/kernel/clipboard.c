#include <string.h>
#include "amni_core/clipboard.h"
static void copy_mime(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_CLIP_MIME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_clip_init(amni_clip_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->generation_seq=1u;
}
int amni_clip_set(amni_clip_ctx_t* ctx, int is_selection, uint32_t kind, const char* mime, const uint8_t* data, uint32_t size, uint32_t owner_pid, uint32_t owner_sid){
    if(!ctx||kind==0u||kind>AMNI_CLIP_KIND_CUSTOM){if(ctx)ctx->rejects++;return 0;}
    if(size>AMNI_CLIP_MAX_BYTES||(size>0u&&!data)){ctx->rejects++;return 0;}
    amni_clip_entry_t* e=is_selection?&ctx->selection:&ctx->primary;
    memset(e,0,sizeof(*e));
    e->kind=kind;
    e->in_use=1u;
    e->size=size;
    e->generation=++ctx->generation_seq;
    e->owner_pid=owner_pid;
    e->owner_sid=owner_sid;
    e->set_ms=ctx->now_ms;
    copy_mime(e->mime,mime);
    if(size>0u)memcpy(e->data,data,size);
    ctx->sets++;
    return 1;
}
int amni_clip_get(amni_clip_ctx_t* ctx, int is_selection, amni_clip_entry_t* out){
    if(!ctx||!out)return 0;
    amni_clip_entry_t* e=is_selection?&ctx->selection:&ctx->primary;
    if(!e->in_use)return 0;
    memcpy(out,e,sizeof(*e));
    ctx->gets++;
    return 1;
}
int amni_clip_clear(amni_clip_ctx_t* ctx, int is_selection){
    if(!ctx)return 0;
    amni_clip_entry_t* e=is_selection?&ctx->selection:&ctx->primary;
    if(!e->in_use)return 0;
    memset(e,0,sizeof(*e));
    ctx->clears++;
    ctx->generation_seq++;
    return 1;
}
uint64_t amni_clip_generation(const amni_clip_ctx_t* ctx, int is_selection){
    if(!ctx)return 0u;
    return is_selection?ctx->selection.generation:ctx->primary.generation;
}
void amni_clip_advance(amni_clip_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
