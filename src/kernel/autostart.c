#include <string.h>
#include "amni_core/autostart.h"
static void amni_autostart_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_autostart_init(amni_autostart_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
void amni_autostart_advance(amni_autostart_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
void amni_autostart_session_start(amni_autostart_ctx_t* ctx){
    if(!ctx)return;
    ctx->session_start_ms=ctx->now_ms;
    for(uint32_t i=0;i<AMNI_AUTOSTART_MAX;i++)if(ctx->entries[i].in_use)ctx->entries[i].did_run=0u;
}
uint32_t amni_autostart_add(amni_autostart_ctx_t* ctx, const char* name, uint32_t app_id, uint64_t delay_ms, int run_once){
    if(!ctx||!name||!name[0]||app_id==0u)return 0u;
    for(uint32_t i=0;i<AMNI_AUTOSTART_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_autostart_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_autostart_strcpy(e->name,name,AMNI_AUTOSTART_NAME_MAX);
            e->app_id=app_id;
            e->enabled=1u;
            e->delay_ms=delay_ms;
            e->run_once=run_once?1u:0u;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
amni_autostart_entry_t* amni_autostart_find(amni_autostart_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_AUTOSTART_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].id==id)return &ctx->entries[i];
    return 0;
}
int amni_autostart_set_enabled(amni_autostart_ctx_t* ctx, uint32_t id, int enabled){
    amni_autostart_entry_t* e=amni_autostart_find(ctx,id);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    e->enabled=enabled?1u:0u;
    return 1;
}
uint32_t amni_autostart_tick(amni_autostart_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t fired=0u;
    uint64_t since=ctx->now_ms-ctx->session_start_ms;
    for(uint32_t i=0;i<AMNI_AUTOSTART_MAX;i++){
        amni_autostart_entry_t* e=&ctx->entries[i];
        if(!e->in_use||!e->enabled)continue;
        if(e->run_once&&e->did_run)continue;
        if(since>=e->delay_ms){
            e->did_run=1u;
            ctx->fires++;
            fired++;
        }
    }
    return fired;
}
