#include <string.h>
#include "amni_core/geoclue.h"
static void amni_gc_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gc_valid_acc(uint32_t a){return a<=AMNI_GC_ACC_EXACT;}
static int amni_gc_valid_prov(uint32_t p){return p<=AMNI_GC_PROV_IP;}
void amni_gc_init(amni_gc_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_gc_create(amni_gc_ctx_t* ctx, const char* desktop, uint32_t accuracy){
    if(!ctx||!desktop||!desktop[0])return 0u;
    if(!amni_gc_valid_acc(accuracy)){ctx->rejected_bad_accuracy++;return 0u;}
    for(uint32_t i=0;i<AMNI_GC_MAX;i++){
        if(!ctx->clients[i].in_use){
            amni_gc_client_t* c=&ctx->clients[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->id=ctx->next_id++;c->accuracy=accuracy;c->active_provider=AMNI_GC_PROV_NETWORK;
            amni_gc_cpy(c->desktop,desktop,AMNI_GC_DESKTOP_MAX);
            ctx->creates++;
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_gc_client_t* amni_gc_find(amni_gc_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_GC_MAX;i++)if(ctx->clients[i].in_use&&ctx->clients[i].id==id)return &ctx->clients[i];
    return 0;
}
int amni_gc_set_provider(amni_gc_ctx_t* ctx, uint32_t id, uint32_t provider){
    if(!ctx)return 0;
    if(!amni_gc_valid_prov(provider)){ctx->rejected_bad_provider++;return 0;}
    amni_gc_client_t* c=amni_gc_find(ctx,id);
    if(!c){ctx->rejected_no_client++;return 0;}
    c->active_provider=provider;return 1;
}
int amni_gc_update_fix(amni_gc_ctx_t* ctx, uint32_t id, int32_t lat_e7, int32_t lon_e7){
    if(!ctx)return 0;
    amni_gc_client_t* c=amni_gc_find(ctx,id);
    if(!c){ctx->rejected_no_client++;return 0;}
    c->lat_e7=lat_e7;c->lon_e7=lon_e7;c->has_fix=1u;ctx->fixes++;return 1;
}
int amni_gc_release(amni_gc_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_gc_client_t* c=amni_gc_find(ctx,id);
    if(!c){ctx->rejected_no_client++;return 0;}
    c->in_use=0u;ctx->releases++;return 1;
}
uint32_t amni_gc_active(const amni_gc_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GC_MAX;i++)if(ctx->clients[i].in_use)n++;
    return n;
}
