#include <string.h>
#include "amni_core/swap.h"
static void recompute_pressure(amni_swap_ctx_t* ctx){
    uint32_t pct=(ctx->used*100u)/AMNI_SWAP_SLOTS_MAX;
    ctx->pressure=pct<50u?AMNI_SWAP_PRESSURE_LOW:(pct<85u?AMNI_SWAP_PRESSURE_MED:AMNI_SWAP_PRESSURE_HIGH);
}
void amni_swap_init(amni_swap_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_swap_out(amni_swap_ctx_t* ctx, uint32_t pid, uint64_t page_id, const uint8_t* page, uint32_t pinned){
    if(!ctx||!page)return 0;
    if(pinned){ctx->rejected_pinned++;return 0;}
    uint32_t slot=AMNI_SWAP_SLOTS_MAX;
    for(uint32_t i=0;i<AMNI_SWAP_SLOTS_MAX;i++)if(!ctx->slots[i].in_use){slot=i;break;}
    if(slot==AMNI_SWAP_SLOTS_MAX){ctx->rejected_full++;return 0;}
    amni_swap_slot_t* s=&ctx->slots[slot];
    s->in_use=1u;
    s->pinned=0u;
    s->owner_pid=pid;
    s->page_id=page_id;
    memcpy(s->data,page,AMNI_SWAP_PAGE_BYTES);
    ctx->used++;
    ctx->swap_outs++;
    recompute_pressure(ctx);
    return 1;
}
int amni_swap_in(amni_swap_ctx_t* ctx, uint64_t page_id, uint8_t* out){
    if(!ctx||!out)return 0;
    for(uint32_t i=0;i<AMNI_SWAP_SLOTS_MAX;i++){
        amni_swap_slot_t* s=&ctx->slots[i];
        if(s->in_use&&s->page_id==page_id){
            memcpy(out,s->data,AMNI_SWAP_PAGE_BYTES);
            memset(s->data,0,AMNI_SWAP_PAGE_BYTES);
            s->in_use=0u;
            ctx->used--;
            ctx->swap_ins++;
            recompute_pressure(ctx);
            return 1;
        }
    }
    return 0;
}
int amni_swap_free(amni_swap_ctx_t* ctx, uint64_t page_id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_SWAP_SLOTS_MAX;i++){
        amni_swap_slot_t* s=&ctx->slots[i];
        if(s->in_use&&s->page_id==page_id){
            memset(s->data,0,AMNI_SWAP_PAGE_BYTES);
            s->in_use=0u;
            ctx->used--;
            recompute_pressure(ctx);
            return 1;
        }
    }
    return 0;
}
uint32_t amni_swap_pressure(const amni_swap_ctx_t* ctx){return ctx?ctx->pressure:0u;}
uint32_t amni_swap_used(const amni_swap_ctx_t* ctx){return ctx?ctx->used:0u;}
