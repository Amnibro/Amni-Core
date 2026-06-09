#include <string.h>
#include "amni_core/touch_gestures.h"
static int32_t amni_tg_abs(int32_t v){return v<0?-v:v;}
void amni_tg_init(amni_tg_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static uint32_t amni_tg_single(amni_tg_ctx_t* ctx, const amni_tg_contact_t* c){
    int32_t dx=c->x1-c->x0;
    int32_t dy=c->y1-c->y0;
    int32_t ax=amni_tg_abs(dx);
    int32_t ay=amni_tg_abs(dy);
    if(ax<8&&ay<8){ctx->taps++;return AMNI_TG_TAP;}
    if(ax>=ay){ctx->swipes++;return dx>0?AMNI_TG_SWIPE_RIGHT:AMNI_TG_SWIPE_LEFT;}
    ctx->swipes++;
    return dy>0?AMNI_TG_SWIPE_DOWN:AMNI_TG_SWIPE_UP;
}
static int32_t amni_tg_dist_sq(int32_t x0, int32_t y0, int32_t x1, int32_t y1){
    int32_t dx=x1-x0;int32_t dy=y1-y0;
    return dx*dx+dy*dy;
}
static uint32_t amni_tg_pair(amni_tg_ctx_t* ctx, const amni_tg_contact_t* a, const amni_tg_contact_t* b){
    int32_t d0=amni_tg_dist_sq(a->x0,a->y0,b->x0,b->y0);
    int32_t d1=amni_tg_dist_sq(a->x1,a->y1,b->x1,b->y1);
    int32_t diff=d1-d0;
    int32_t adiff=amni_tg_abs(diff);
    int32_t cx0=a->x1-a->x0;
    int32_t cy0=a->y1-a->y0;
    int32_t cx1=b->x1-b->x0;
    int32_t cy1=b->y1-b->y0;
    int32_t cross=cx0*cy1-cy0*cx1;
    int32_t across=amni_tg_abs(cross);
    if(across>adiff){
        ctx->rotations++;
        return cross>0?AMNI_TG_ROTATE_CCW:AMNI_TG_ROTATE_CW;
    }
    ctx->pinches++;
    return diff>0?AMNI_TG_PINCH_OUT:AMNI_TG_PINCH_IN;
}
uint32_t amni_tg_recognize(amni_tg_ctx_t* ctx, const amni_tg_contact_t* contacts, uint32_t count){
    if(!ctx||!contacts){if(ctx)ctx->nones++;return AMNI_TG_NONE;}
    if(count<1u||count>AMNI_TG_CONTACT_MAX){ctx->rejected_bad_count++;return AMNI_TG_NONE;}
    if(count==1u)return amni_tg_single(ctx,&contacts[0]);
    return amni_tg_pair(ctx,&contacts[0],&contacts[1]);
}
uint64_t amni_tg_total(const amni_tg_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->taps+ctx->swipes+ctx->pinches+ctx->rotations;
}
