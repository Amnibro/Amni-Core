#include <string.h>
#include "amni_core/upower.h"
static int amni_up_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_up_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_up_init(amni_up_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_up_dev_t* amni_up_find(amni_up_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_UP_MAX;i++)if(ctx->devs[i].in_use&&amni_up_streq(ctx->devs[i].name,name))return &ctx->devs[i];
    return 0;
}
int amni_up_add(amni_up_ctx_t* ctx, const char* name, uint32_t type){
    if(!ctx||!name||!name[0])return 0;
    if(type>AMNI_UP_TYPE_PHONE){ctx->rejected_bad_type++;return 0;}
    if(amni_up_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_UP_MAX;i++){
        if(!ctx->devs[i].in_use){
            amni_up_dev_t* d=&ctx->devs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->type=type;d->state=AMNI_UP_STATE_UNKNOWN;d->is_present=1u;
            amni_up_strcpy(d->name,name,AMNI_UP_NAME_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_up_set_state(amni_up_ctx_t* ctx, const char* name, uint32_t state, uint32_t percentage){
    amni_up_dev_t* d=amni_up_find(ctx,name);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    if(state>AMNI_UP_STATE_FULL){ctx->rejected_bad_state++;return 0;}
    if(percentage>100u){ctx->rejected_bad_pct++;return 0;}
    d->state=state;d->percentage=percentage;ctx->state_changes++;return 1;
}
int amni_up_present(amni_up_ctx_t* ctx, const char* name, uint32_t is_present){
    amni_up_dev_t* d=amni_up_find(ctx,name);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    d->is_present=is_present?1u:0u;return 1;
}
uint32_t amni_up_on_battery(const amni_up_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t ac_online=0u;
    for(uint32_t i=0;i<AMNI_UP_MAX;i++){
        const amni_up_dev_t* d=&ctx->devs[i];
        if(!d->in_use||!d->is_present)continue;
        if(d->type==AMNI_UP_TYPE_AC)ac_online=1u;
    }
    return ac_online?0u:1u;
}
uint32_t amni_up_count(const amni_up_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_UP_MAX;i++)if(ctx->devs[i].in_use)n++;
    return n;
}
