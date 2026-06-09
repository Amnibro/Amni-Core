#include <string.h>
#include "amni_core/wayland_seat.h"
void amni_wlseat_init(amni_wlseat_ctx_t* ctx, uint32_t capabilities){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->capabilities=capabilities;
}
static int amni_wlseat_find(amni_wlseat_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_WLSEAT_CLIENT_MAX;i++)if(ctx->clients[i].in_use&&ctx->clients[i].id==id)return (int)i;
    return -1;
}
int amni_wlseat_bind(amni_wlseat_ctx_t* ctx, uint32_t client_id){
    if(!ctx||client_id==0u)return 0;
    if(amni_wlseat_find(ctx,client_id)>=0){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_WLSEAT_CLIENT_MAX;i++){
        if(!ctx->clients[i].in_use){
            ctx->clients[i].in_use=1u;ctx->clients[i].id=client_id;
            ctx->binds++;return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_wlseat_unbind(amni_wlseat_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    int i=amni_wlseat_find(ctx,client_id);
    if(i<0){ctx->rejected_unknown++;return 0;}
    ctx->clients[i].in_use=0u;ctx->clients[i].id=0u;
    if(ctx->has_kb_focus&&ctx->kb_focus_id==client_id)ctx->has_kb_focus=0u;
    if(ctx->has_ptr_focus&&ctx->ptr_focus_id==client_id)ctx->has_ptr_focus=0u;
    ctx->unbinds++;return 1;
}
int amni_wlseat_set_keyboard_focus(amni_wlseat_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    if(!(ctx->capabilities&AMNI_WLSEAT_CAP_KEYBOARD)){ctx->rejected_no_cap++;return 0;}
    if(amni_wlseat_find(ctx,client_id)<0){ctx->rejected_unknown++;return 0;}
    ctx->kb_focus_id=client_id;ctx->has_kb_focus=1u;ctx->focus_kb_sets++;return 1;
}
int amni_wlseat_set_pointer_focus(amni_wlseat_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    if(!(ctx->capabilities&AMNI_WLSEAT_CAP_POINTER)){ctx->rejected_no_cap++;return 0;}
    if(amni_wlseat_find(ctx,client_id)<0){ctx->rejected_unknown++;return 0;}
    ctx->ptr_focus_id=client_id;ctx->has_ptr_focus=1u;ctx->focus_ptr_sets++;return 1;
}
int amni_wlseat_clear_keyboard_focus(amni_wlseat_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->has_kb_focus=0u;ctx->kb_focus_id=0u;return 1;
}
uint32_t amni_wlseat_client_count(const amni_wlseat_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_WLSEAT_CLIENT_MAX;i++)if(ctx->clients[i].in_use)n++;
    return n;
}
