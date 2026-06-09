#include <string.h>
#include "amni_core/nscd.h"
static void amni_nscd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_nscd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static int amni_nscd_valid(uint32_t db){return db<=AMNI_NSCD_DB_SERVICES;}
void amni_nscd_init(amni_nscd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
void amni_nscd_set_now(amni_nscd_ctx_t* ctx, uint64_t now_ts){if(ctx)ctx->now_ts=now_ts;}
int amni_nscd_put(amni_nscd_ctx_t* ctx, uint32_t db, const char* key, const char* value, uint64_t ttl_s){
    if(!ctx||!key||!value)return 0;
    if(!amni_nscd_valid(db)){ctx->rejected_bad_db++;return 0;}
    if(!key[0]){ctx->rejected_empty_key++;return 0;}
    for(uint32_t i=0;i<AMNI_NSCD_MAX;i++){
        amni_nscd_entry_t* e=&ctx->entries[i];
        if(e->in_use&&e->db==db&&amni_nscd_eq(e->key,key)){
            amni_nscd_cpy(e->value,value,AMNI_NSCD_VAL_MAX);
            e->ttl_until=ctx->now_ts+ttl_s;
            ctx->puts++;
            return 1;
        }
    }
    for(uint32_t i=0;i<AMNI_NSCD_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_nscd_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->db=db;e->ttl_until=ctx->now_ts+ttl_s;
            amni_nscd_cpy(e->key,key,AMNI_NSCD_KEY_MAX);
            amni_nscd_cpy(e->value,value,AMNI_NSCD_VAL_MAX);
            ctx->puts++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
const char* amni_nscd_get(amni_nscd_ctx_t* ctx, uint32_t db, const char* key){
    if(!ctx||!key)return 0;
    for(uint32_t i=0;i<AMNI_NSCD_MAX;i++){
        amni_nscd_entry_t* e=&ctx->entries[i];
        if(!e->in_use||e->db!=db||!amni_nscd_eq(e->key,key))continue;
        if(ctx->now_ts>=e->ttl_until){e->in_use=0u;ctx->expired++;ctx->misses++;return 0;}
        ctx->hits++;
        return e->value;
    }
    ctx->misses++;
    return 0;
}
int amni_nscd_invalidate(amni_nscd_ctx_t* ctx, uint32_t db){
    if(!ctx)return 0;
    if(!amni_nscd_valid(db)){ctx->rejected_bad_db++;return 0;}
    for(uint32_t i=0;i<AMNI_NSCD_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].db==db)ctx->entries[i].in_use=0u;
    ctx->invalidates++;
    return 1;
}
uint32_t amni_nscd_count(const amni_nscd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NSCD_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
