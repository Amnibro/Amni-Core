#include <string.h>
#include "amni_core/thermald.h"
static int amni_thermald_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_thermald_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_thermald_init(amni_thermald_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_thermald_zone_t* amni_thermald_find(amni_thermald_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_THERMALD_MAX;i++)if(ctx->zones[i].in_use&&amni_thermald_streq(ctx->zones[i].name,name))return &ctx->zones[i];
    return 0;
}
int amni_thermald_register(amni_thermald_ctx_t* ctx, const char* name, uint32_t trip_passive, uint32_t trip_active, uint32_t trip_shutdown){
    if(!ctx||!name||!name[0])return 0;
    if(!(trip_passive<trip_active&&trip_active<trip_shutdown)){ctx->rejected_bad_trips++;return 0;}
    if(amni_thermald_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_THERMALD_MAX;i++){
        if(!ctx->zones[i].in_use){
            amni_thermald_zone_t* z=&ctx->zones[i];
            memset(z,0,sizeof(*z));
            z->in_use=1u;z->trip_passive=trip_passive;z->trip_active=trip_active;z->trip_shutdown=trip_shutdown;
            z->cooling=AMNI_THERMALD_COOL_NONE;
            amni_thermald_strcpy(z->name,name,AMNI_THERMALD_NAME_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_thermald_update(amni_thermald_ctx_t* ctx, const char* name, uint32_t temp_c){
    amni_thermald_zone_t* z=amni_thermald_find(ctx,name);
    if(!z){if(ctx)ctx->rejected_unknown++;return AMNI_THERMALD_COOL_NONE;}
    z->temp_c=temp_c;
    uint32_t c=AMNI_THERMALD_COOL_NONE;
    if(temp_c>=z->trip_shutdown){c=AMNI_THERMALD_COOL_SHUTDOWN;ctx->shutdown_events++;}
    else if(temp_c>=z->trip_active){c=AMNI_THERMALD_COOL_ACTIVE;ctx->active_events++;}
    else if(temp_c>=z->trip_passive){c=AMNI_THERMALD_COOL_PASSIVE;ctx->passive_events++;}
    z->cooling=c;ctx->updates++;
    return c;
}
uint32_t amni_thermald_zone_cooling(const amni_thermald_ctx_t* ctx, const char* name){
    if(!ctx||!name)return AMNI_THERMALD_COOL_NONE;
    for(uint32_t i=0;i<AMNI_THERMALD_MAX;i++)if(ctx->zones[i].in_use&&amni_thermald_streq(ctx->zones[i].name,name))return ctx->zones[i].cooling;
    return AMNI_THERMALD_COOL_NONE;
}
uint32_t amni_thermald_count(const amni_thermald_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_THERMALD_MAX;i++)if(ctx->zones[i].in_use)n++;
    return n;
}
