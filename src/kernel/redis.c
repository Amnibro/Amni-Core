#include <string.h>
#include "amni_core/redis.h"
static void amni_redis_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_redis_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_redis_init(amni_redis_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_redis_kv_t* amni_redis_find(amni_redis_ctx_t* ctx, const char* key){
    for(uint32_t i=0;i<AMNI_REDIS_MAX;i++)if(ctx->kv[i].in_use&&amni_redis_eq(ctx->kv[i].key,key))return &ctx->kv[i];
    return 0;
}
int amni_redis_set(amni_redis_ctx_t* ctx, const char* key, const char* val){
    if(!ctx||!key||!val)return 0;
    if(!key[0]){ctx->rejected_empty_key++;return 0;}
    amni_redis_kv_t* e=amni_redis_find(ctx,key);
    if(e){
        e->expired=0u;
        amni_redis_cpy(e->val,val,AMNI_REDIS_VAL_MAX);
        ctx->sets++;
        return 1;
    }
    for(uint32_t i=0;i<AMNI_REDIS_MAX;i++){
        if(!ctx->kv[i].in_use){
            amni_redis_kv_t* k=&ctx->kv[i];
            memset(k,0,sizeof(*k));
            k->in_use=1u;
            amni_redis_cpy(k->key,key,AMNI_REDIS_KEY_MAX);
            amni_redis_cpy(k->val,val,AMNI_REDIS_VAL_MAX);
            ctx->sets++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_redis_get(amni_redis_ctx_t* ctx, const char* key, char* out, uint32_t cap){
    if(!ctx||!key||!out||cap==0u)return 0;
    ctx->gets++;
    amni_redis_kv_t* e=amni_redis_find(ctx,key);
    if(!e||e->expired){ctx->rejected_missing++;out[0]=0;return 0;}
    amni_redis_cpy(out,e->val,cap);
    ctx->hits++;
    return 1;
}
int amni_redis_del(amni_redis_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    amni_redis_kv_t* e=amni_redis_find(ctx,key);
    if(!e){ctx->rejected_missing++;return 0;}
    e->in_use=0u;ctx->dels++;return 1;
}
int amni_redis_expire(amni_redis_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    amni_redis_kv_t* e=amni_redis_find(ctx,key);
    if(!e){ctx->rejected_missing++;return 0;}
    e->expired=1u;ctx->expires++;return 1;
}
uint32_t amni_redis_size(const amni_redis_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_REDIS_MAX;i++)if(ctx->kv[i].in_use&&!ctx->kv[i].expired)n++;
    return n;
}
