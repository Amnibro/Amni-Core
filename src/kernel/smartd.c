#include <string.h>
#include "amni_core/smartd.h"
static int amni_smartd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_smartd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_smartd_init(amni_smartd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_smartd_drive_t* amni_smartd_find(amni_smartd_ctx_t* ctx, const char* dev){
    if(!ctx||!dev)return 0;
    for(uint32_t i=0;i<AMNI_SMARTD_MAX;i++)if(ctx->drives[i].in_use&&amni_smartd_streq(ctx->drives[i].dev,dev))return &ctx->drives[i];
    return 0;
}
int amni_smartd_register(amni_smartd_ctx_t* ctx, const char* dev){
    if(!ctx||!dev||!dev[0])return 0;
    if(amni_smartd_find(ctx,dev)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_SMARTD_MAX;i++){
        if(!ctx->drives[i].in_use){
            amni_smartd_drive_t* d=&ctx->drives[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            d->last_health=AMNI_SMARTD_HEALTH_HEALTHY;
            amni_smartd_strcpy(d->dev,dev,AMNI_SMARTD_DEV_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_smartd_update(amni_smartd_ctx_t* ctx, const char* dev, uint32_t reallocated, uint32_t temp_c){
    amni_smartd_drive_t* d=amni_smartd_find(ctx,dev);
    if(!d){if(ctx)ctx->rejected_unknown++;return 0;}
    d->reallocated_sectors=reallocated;
    d->temp_c=temp_c;
    return 1;
}
uint32_t amni_smartd_check(amni_smartd_ctx_t* ctx, const char* dev){
    amni_smartd_drive_t* d=amni_smartd_find(ctx,dev);
    if(!d){if(ctx)ctx->rejected_unknown++;return AMNI_SMARTD_HEALTH_FAILING;}
    uint32_t h=AMNI_SMARTD_HEALTH_HEALTHY;
    if(d->reallocated_sectors>=AMNI_SMARTD_WARN_REALLOC||d->temp_c>=AMNI_SMARTD_WARN_TEMP_C)h=AMNI_SMARTD_HEALTH_WARNING;
    if(d->reallocated_sectors>=AMNI_SMARTD_FAIL_REALLOC||d->temp_c>=AMNI_SMARTD_FAIL_TEMP_C)h=AMNI_SMARTD_HEALTH_FAILING;
    d->last_health=h;
    ctx->checks++;
    if(h==AMNI_SMARTD_HEALTH_WARNING)ctx->warnings++;
    if(h==AMNI_SMARTD_HEALTH_FAILING)ctx->failings++;
    return h;
}
uint32_t amni_smartd_count(const amni_smartd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SMARTD_MAX;i++)if(ctx->drives[i].in_use)n++;
    return n;
}
