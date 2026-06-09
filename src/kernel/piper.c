#include <string.h>
#include "amni_core/piper.h"
static void amni_piper_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_piper_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_piper_init(amni_piper_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_piper_bind_t* amni_piper_find(amni_piper_ctx_t* ctx, const char* device, uint32_t button){
    for(uint32_t i=0;i<AMNI_PIPER_MAX;i++){
        amni_piper_bind_t* b=&ctx->binds[i];
        if(b->in_use&&amni_piper_eq(b->device,device)&&b->button==button)return b;
    }
    return 0;
}
int amni_piper_bind(amni_piper_ctx_t* ctx, const char* device, uint32_t button, const char* action){
    if(!ctx||!device||!action||!device[0])return 0;
    if(button>=AMNI_PIPER_BTN_MAX){ctx->rejected_bad_button++;return 0;}
    if(!action[0]){ctx->rejected_empty_action++;return 0;}
    if(amni_piper_find(ctx,device,button)){ctx->rejected_dup_button++;return 0;}
    for(uint32_t i=0;i<AMNI_PIPER_MAX;i++){
        if(!ctx->binds[i].in_use){
            amni_piper_bind_t* b=&ctx->binds[i];
            memset(b,0,sizeof(*b));
            b->in_use=1u;b->button=button;
            amni_piper_cpy(b->device,device,AMNI_PIPER_DEV_MAX);
            amni_piper_cpy(b->action,action,AMNI_PIPER_ACTION_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_piper_unbind(amni_piper_ctx_t* ctx, const char* device, uint32_t button){
    if(!ctx||!device)return 0;
    amni_piper_bind_t* b=amni_piper_find(ctx,device,button);
    if(!b){ctx->rejected_unknown++;return 0;}
    b->in_use=0u;ctx->removes++;return 1;
}
int amni_piper_fire(amni_piper_ctx_t* ctx, const char* device, uint32_t button){
    if(!ctx||!device)return 0;
    amni_piper_bind_t* b=amni_piper_find(ctx,device,button);
    if(!b){ctx->rejected_unknown++;return 0;}
    b->fires++;ctx->fires_total++;return 1;
}
uint32_t amni_piper_count(const amni_piper_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_PIPER_MAX;i++)if(ctx->binds[i].in_use)n++;
    return n;
}
