#include <string.h>
#include "amni_core/systray.h"
static int amni_systray_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_systray_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_systray_init(amni_systray_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_systray_item_t* amni_systray_find(amni_systray_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SYSTRAY_MAX;i++)if(ctx->items[i].in_use&&ctx->items[i].id==id)return &ctx->items[i];
    return 0;
}
uint32_t amni_systray_add(amni_systray_ctx_t* ctx, const char* app, uint32_t app_id, const char* tooltip){
    if(!ctx||!app||!app[0])return 0u;
    for(uint32_t i=0;i<AMNI_SYSTRAY_MAX;i++){
        if(ctx->items[i].in_use&&ctx->items[i].app_id==app_id&&amni_systray_streq(ctx->items[i].app,app)){
            ctx->rejected_dup++;
            return 0u;
        }
    }
    for(uint32_t i=0;i<AMNI_SYSTRAY_MAX;i++){
        if(!ctx->items[i].in_use){
            amni_systray_item_t* it=&ctx->items[i];
            memset(it,0,sizeof(*it));
            it->in_use=1u;
            it->id=ctx->next_id++;
            it->app_id=app_id;
            amni_systray_strcpy(it->app,app,AMNI_SYSTRAY_NAME_MAX);
            if(tooltip)amni_systray_strcpy(it->tooltip,tooltip,AMNI_SYSTRAY_TIP_MAX);
            it->status=AMNI_SYSTRAY_STATUS_ACTIVE;
            ctx->adds++;
            return it->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_systray_set_status(amni_systray_ctx_t* ctx, uint32_t id, uint32_t status){
    amni_systray_item_t* it=amni_systray_find(ctx,id);
    if(!it||status>AMNI_SYSTRAY_STATUS_ATTENTION)return 0;
    it->status=status;
    return 1;
}
int amni_systray_set_tooltip(amni_systray_ctx_t* ctx, uint32_t id, const char* tooltip){
    amni_systray_item_t* it=amni_systray_find(ctx,id);
    if(!it||!tooltip)return 0;
    amni_systray_strcpy(it->tooltip,tooltip,AMNI_SYSTRAY_TIP_MAX);
    return 1;
}
int amni_systray_remove(amni_systray_ctx_t* ctx, uint32_t id){
    amni_systray_item_t* it=amni_systray_find(ctx,id);
    if(!it)return 0;
    memset(it,0,sizeof(*it));
    ctx->removes++;
    return 1;
}
uint32_t amni_systray_count(const amni_systray_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SYSTRAY_MAX;i++)if(ctx->items[i].in_use)n++;
    return n;
}
