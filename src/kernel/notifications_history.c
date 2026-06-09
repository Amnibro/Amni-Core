#include <string.h>
#include "amni_core/notifications_history.h"
static int amni_nhist_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_nhist_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_nhist_init(amni_nhist_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
void amni_nhist_advance(amni_nhist_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
uint32_t amni_nhist_push(amni_nhist_ctx_t* ctx, const char* app, const char* body, uint32_t severity){
    if(!ctx||!app||!body)return 0u;
    if(severity>AMNI_NHIST_SEV_MAX){ctx->rejected_bad_severity++;return 0u;}
    uint32_t slot;
    if(ctx->count<AMNI_NHIST_MAX){
        slot=(ctx->head+ctx->count)%AMNI_NHIST_MAX;
        ctx->count++;
    }else{
        slot=ctx->head;
        ctx->head=(ctx->head+1u)%AMNI_NHIST_MAX;
        ctx->evicted++;
    }
    amni_nhist_entry_t* e=&ctx->entries[slot];
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->id=ctx->next_id++;
    amni_nhist_strcpy(e->app,app,AMNI_NHIST_APP_MAX);
    amni_nhist_strcpy(e->body,body,AMNI_NHIST_BODY_MAX);
    e->severity=severity;
    e->ts_ms=ctx->now_ms;
    ctx->pushed++;
    return e->id;
}
uint32_t amni_nhist_filter_by_app(const amni_nhist_ctx_t* ctx, const char* app, uint32_t* out_ids, uint32_t out_max){
    if(!ctx||!app||!out_ids||out_max==0u)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<ctx->count&&n<out_max;i++){
        uint32_t idx=(ctx->head+i)%AMNI_NHIST_MAX;
        if(ctx->entries[idx].in_use&&amni_nhist_streq(ctx->entries[idx].app,app))out_ids[n++]=ctx->entries[idx].id;
    }
    return n;
}
const amni_nhist_entry_t* amni_nhist_find(const amni_nhist_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<ctx->count;i++){
        uint32_t idx=(ctx->head+i)%AMNI_NHIST_MAX;
        if(ctx->entries[idx].in_use&&ctx->entries[idx].id==id)return &ctx->entries[idx];
    }
    return 0;
}
void amni_nhist_clear(amni_nhist_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx->entries,0,sizeof(ctx->entries));
    ctx->head=0u;
    ctx->count=0u;
}
