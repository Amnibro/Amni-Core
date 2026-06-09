#include <string.h>
#include "amni_core/xkb_layout.h"
static int amni_xkb_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_xkb_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_xkb_init(amni_xkb_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_xkb_add(amni_xkb_ctx_t* ctx, const char* code, const char* variant){
    if(!ctx||!code||!code[0])return 0u;
    for(uint32_t i=0;i<AMNI_XKB_MAX;i++){
        if(ctx->layouts[i].in_use&&amni_xkb_streq(ctx->layouts[i].code,code)&&amni_xkb_streq(ctx->layouts[i].variant,variant?variant:"")){ctx->rejected_dup++;return 0u;}
    }
    for(uint32_t i=0;i<AMNI_XKB_MAX;i++){
        if(!ctx->layouts[i].in_use){
            amni_xkb_layout_t* l=&ctx->layouts[i];
            memset(l,0,sizeof(*l));
            l->in_use=1u;
            l->id=ctx->next_id++;
            amni_xkb_strcpy(l->code,code,AMNI_XKB_CODE_MAX);
            if(variant)amni_xkb_strcpy(l->variant,variant,AMNI_XKB_VARIANT_MAX);
            if(ctx->active_id==0u)ctx->active_id=l->id;
            return l->id;
        }
    }
    return 0u;
}
static amni_xkb_layout_t* amni_xkb_find(amni_xkb_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_XKB_MAX;i++)if(ctx->layouts[i].in_use&&ctx->layouts[i].id==id)return &ctx->layouts[i];
    return 0;
}
int amni_xkb_switch(amni_xkb_ctx_t* ctx, uint32_t id){
    amni_xkb_layout_t* l=amni_xkb_find(ctx,id);
    if(!l){if(ctx)ctx->rejected_unknown++;return 0;}
    ctx->active_id=id;
    ctx->switches++;
    return 1;
}
int amni_xkb_cycle(amni_xkb_ctx_t* ctx){
    if(!ctx||ctx->active_id==0u)return 0;
    int active_idx=-1;
    for(uint32_t i=0;i<AMNI_XKB_MAX;i++)if(ctx->layouts[i].in_use&&ctx->layouts[i].id==ctx->active_id){active_idx=(int)i;break;}
    if(active_idx<0)return 0;
    for(uint32_t step=1u;step<=AMNI_XKB_MAX;step++){
        uint32_t idx=((uint32_t)active_idx+step)%AMNI_XKB_MAX;
        if(ctx->layouts[idx].in_use&&ctx->layouts[idx].id!=ctx->active_id){
            ctx->active_id=ctx->layouts[idx].id;
            ctx->switches++;
            return 1;
        }
    }
    return 0;
}
amni_xkb_layout_t* amni_xkb_active(amni_xkb_ctx_t* ctx){
    return amni_xkb_find(ctx,ctx?ctx->active_id:0u);
}
uint32_t amni_xkb_count(const amni_xkb_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_XKB_MAX;i++)if(ctx->layouts[i].in_use)n++;
    return n;
}
