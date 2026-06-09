#include <string.h>
#include "amni_core/kbd_shortcuts.h"
static void amni_kbdsc_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_kbdsc_init(amni_kbdsc_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_kbdsc_bind_t* amni_kbdsc_find(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_KBDSC_MAX;i++)if(ctx->binds[i].in_use&&ctx->binds[i].mods==mods&&ctx->binds[i].key==key)return &ctx->binds[i];
    return 0;
}
int amni_kbdsc_bind(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key, const char* action){
    if(!ctx||!action||!action[0])return 0;
    if(amni_kbdsc_find(ctx,mods,key)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_KBDSC_MAX;i++){
        if(!ctx->binds[i].in_use){
            amni_kbdsc_bind_t* b=&ctx->binds[i];
            memset(b,0,sizeof(*b));
            b->in_use=1u;
            b->mods=mods;
            b->key=key;
            amni_kbdsc_strcpy(b->action,action,AMNI_KBDSC_ACTION_MAX);
            ctx->binds_ok++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_kbdsc_unbind(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key){
    amni_kbdsc_bind_t* b=amni_kbdsc_find(ctx,mods,key);
    if(!b){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(b,0,sizeof(*b));
    ctx->unbinds_ok++;
    return 1;
}
const char* amni_kbdsc_dispatch(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key){
    amni_kbdsc_bind_t* b=amni_kbdsc_find(ctx,mods,key);
    if(!b){if(ctx)ctx->misses++;return 0;}
    ctx->dispatches++;
    return b->action;
}
uint32_t amni_kbdsc_count(const amni_kbdsc_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_KBDSC_MAX;i++)if(ctx->binds[i].in_use)n++;
    return n;
}
