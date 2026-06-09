#include <string.h>
#include "amni_core/display_mgr.h"
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_DISPLAY_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_display_mgr_init(amni_display_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
int amni_display_edid_valid(const uint8_t* h){
    if(!h)return 0;
    static const uint8_t expect[8]={0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
    return memcmp(h,expect,8)==0;
}
uint32_t amni_display_attach(amni_display_ctx_t* ctx, const char* name, uint32_t w, uint32_t h, uint32_t hz, uint32_t dpi, const uint8_t* edid_header_8){
    if(!ctx)return 0u;
    if(w==0u||w>AMNI_DISPLAY_W_MAX||h==0u||h>AMNI_DISPLAY_H_MAX||hz<AMNI_DISPLAY_HZ_MIN||hz>AMNI_DISPLAY_HZ_MAX){ctx->rejected_edid++;return 0u;}
    if(edid_header_8&&!amni_display_edid_valid(edid_header_8)){ctx->rejected_edid++;return 0u;}
    uint32_t slot=AMNI_DISPLAY_MAX;
    for(uint32_t i=0;i<AMNI_DISPLAY_MAX;i++)if(!ctx->displays[i].in_use){slot=i;break;}
    if(slot==AMNI_DISPLAY_MAX)return 0u;
    amni_display_t* d=&ctx->displays[slot];
    memset(d,0,sizeof(*d));
    d->in_use=1u;
    d->id=ctx->next_id++;
    copy_name(d->name,name);
    d->width=w;
    d->height=h;
    d->refresh_hz=hz;
    d->dpi=dpi;
    d->connected=1u;
    d->layout=AMNI_DISPLAY_LAYOUT_STANDALONE;
    if(ctx->display_count==0u){d->primary=1u;ctx->primary_changes++;}
    ctx->display_count++;
    ctx->attach_count++;
    return d->id;
}
amni_display_t* amni_display_find(amni_display_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_DISPLAY_MAX;i++)if(ctx->displays[i].in_use&&ctx->displays[i].id==id)return &ctx->displays[i];
    return 0;
}
int amni_display_detach(amni_display_ctx_t* ctx, uint32_t id){
    amni_display_t* d=amni_display_find(ctx,id);
    if(!d)return 0;
    uint32_t was_primary=d->primary;
    d->in_use=0u;
    ctx->display_count--;
    ctx->detach_count++;
    if(was_primary&&ctx->display_count>0u){
        for(uint32_t i=0;i<AMNI_DISPLAY_MAX;i++)if(ctx->displays[i].in_use){ctx->displays[i].primary=1u;ctx->primary_changes++;break;}
    }
    return 1;
}
int amni_display_set_primary(amni_display_ctx_t* ctx, uint32_t id){
    amni_display_t* target=amni_display_find(ctx,id);
    if(!target||!target->connected)return 0;
    for(uint32_t i=0;i<AMNI_DISPLAY_MAX;i++)ctx->displays[i].primary=0u;
    target->primary=1u;
    ctx->primary_changes++;
    return 1;
}
int amni_display_arrange(amni_display_ctx_t* ctx, uint32_t id, uint32_t layout, uint32_t anchor_id){
    amni_display_t* d=amni_display_find(ctx,id);
    if(!d||layout>AMNI_DISPLAY_LAYOUT_MIRROR){if(ctx)ctx->rejected_layout++;return 0;}
    if(layout==AMNI_DISPLAY_LAYOUT_STANDALONE){d->layout=layout;d->x=0;d->y=0;d->anchor_id=0u;ctx->layout_changes++;return 1;}
    amni_display_t* a=amni_display_find(ctx,anchor_id);
    if(!a||a==d){ctx->rejected_layout++;return 0;}
    d->layout=layout;
    d->anchor_id=anchor_id;
    if(layout==AMNI_DISPLAY_LAYOUT_LEFT_OF){d->x=a->x-(int32_t)d->width;d->y=a->y;}
    else if(layout==AMNI_DISPLAY_LAYOUT_RIGHT_OF){d->x=a->x+(int32_t)a->width;d->y=a->y;}
    else if(layout==AMNI_DISPLAY_LAYOUT_ABOVE){d->x=a->x;d->y=a->y-(int32_t)d->height;}
    else if(layout==AMNI_DISPLAY_LAYOUT_BELOW){d->x=a->x;d->y=a->y+(int32_t)a->height;}
    else if(layout==AMNI_DISPLAY_LAYOUT_MIRROR){d->x=a->x;d->y=a->y;}
    ctx->layout_changes++;
    return 1;
}
uint32_t amni_display_primary_id(const amni_display_ctx_t* ctx){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_DISPLAY_MAX;i++)if(ctx->displays[i].in_use&&ctx->displays[i].primary)return ctx->displays[i].id;
    return 0u;
}
uint32_t amni_display_count(const amni_display_ctx_t* ctx){return ctx?ctx->display_count:0u;}
