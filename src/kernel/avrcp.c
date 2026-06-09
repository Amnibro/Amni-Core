#include <string.h>
#include "amni_core/avrcp.h"
void amni_avrcp_init(amni_avrcp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_avrcp_controller_t* amni_avrcp_find(amni_avrcp_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_AVRCP_CONTROLLERS_MAX;i++)if(ctx->controllers[i].in_use&&ctx->controllers[i].id==id)return &ctx->controllers[i];
    return 0;
}
uint32_t amni_avrcp_attach(amni_avrcp_ctx_t* ctx, const amni_bt_ctx_t* bt, const uint8_t addr[6]){
    if(!ctx||!bt||!addr)return 0u;
    if(!amni_bt_is_paired(bt,addr)){ctx->rejected_unpaired++;return 0u;}
    for(uint32_t i=0;i<AMNI_AVRCP_CONTROLLERS_MAX;i++){
        if(!ctx->controllers[i].in_use){
            amni_avrcp_controller_t* c=&ctx->controllers[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;
            c->id=ctx->next_id++;
            memcpy(c->addr,addr,6);
            c->volume=50u;
            return c->id;
        }
    }
    return 0u;
}
int amni_avrcp_passthrough(amni_avrcp_ctx_t* ctx, uint32_t id, uint8_t opcode){
    amni_avrcp_controller_t* c=amni_avrcp_find(ctx,id);
    if(!c)return 0;
    switch(opcode){
        case AMNI_AVRCP_OP_PLAY:case AMNI_AVRCP_OP_PAUSE:case AMNI_AVRCP_OP_STOP:
        case AMNI_AVRCP_OP_NEXT:case AMNI_AVRCP_OP_PREV:
        case AMNI_AVRCP_OP_VOL_UP:case AMNI_AVRCP_OP_VOL_DOWN:
            c->commands_received++;
            if(opcode==AMNI_AVRCP_OP_VOL_UP&&c->volume<100u)c->volume++;
            if(opcode==AMNI_AVRCP_OP_VOL_DOWN&&c->volume>0u)c->volume--;
            return 1;
        default:
            ctx->rejected_unknown_op++;return 0;
    }
}
int amni_avrcp_set_volume(amni_avrcp_ctx_t* ctx, uint32_t id, uint32_t volume){
    amni_avrcp_controller_t* c=amni_avrcp_find(ctx,id);
    if(!c)return 0;
    if(volume>100u){ctx->rejected_volume++;return 0;}
    c->volume=volume;
    return 1;
}
int amni_avrcp_detach(amni_avrcp_ctx_t* ctx, uint32_t id){
    amni_avrcp_controller_t* c=amni_avrcp_find(ctx,id);
    if(!c)return 0;
    memset(c,0,sizeof(*c));
    return 1;
}
