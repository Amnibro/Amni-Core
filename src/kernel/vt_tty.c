#include <string.h>
#include "amni_core/vt_tty.h"
void amni_vt_init(amni_vt_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->current=1u;
    ctx->ttys[0].opened=1u;
    ctx->ttys[0].active=1u;
}
static int amni_vt_valid(uint32_t vt_id){
    return vt_id>=1u&&vt_id<=AMNI_VT_MAX;
}
int amni_vt_open(amni_vt_ctx_t* ctx, uint32_t vt_id){
    if(!ctx)return 0;
    if(!amni_vt_valid(vt_id)){ctx->rejected_unknown++;return 0;}
    amni_vt_tty_t* t=&ctx->ttys[vt_id-1u];
    if(t->opened){ctx->rejected_already_open++;return 0;}
    t->opened=1u;
    ctx->opens++;
    return 1;
}
int amni_vt_close(amni_vt_ctx_t* ctx, uint32_t vt_id){
    if(!ctx)return 0;
    if(!amni_vt_valid(vt_id)){ctx->rejected_unknown++;return 0;}
    amni_vt_tty_t* t=&ctx->ttys[vt_id-1u];
    if(!t->opened){ctx->rejected_not_open++;return 0;}
    if(ctx->current==vt_id){ctx->rejected_not_open++;return 0;}
    t->opened=0u;
    t->active=0u;
    ctx->closes++;
    return 1;
}
int amni_vt_switch(amni_vt_ctx_t* ctx, uint32_t vt_id){
    if(!ctx)return 0;
    if(!amni_vt_valid(vt_id)){ctx->rejected_unknown++;return 0;}
    amni_vt_tty_t* t=&ctx->ttys[vt_id-1u];
    if(!t->opened){ctx->rejected_not_open++;return 0;}
    if(ctx->current>=1u&&ctx->current<=AMNI_VT_MAX)ctx->ttys[ctx->current-1u].active=0u;
    ctx->current=vt_id;
    t->active=1u;
    t->switches++;
    ctx->switches++;
    return 1;
}
uint32_t amni_vt_current(const amni_vt_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->current;
}
uint32_t amni_vt_opened_count(const amni_vt_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_VT_MAX;i++)if(ctx->ttys[i].opened)n++;
    return n;
}
