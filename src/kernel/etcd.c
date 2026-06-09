#include <string.h>
#include "amni_core/etcd.h"
static void amni_etcd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_etcd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_etcd_init(amni_etcd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_etcd_kv_t* amni_etcd_find(amni_etcd_ctx_t* ctx, const char* key){
    for(uint32_t i=0;i<AMNI_ETCD_KV_MAX;i++)if(ctx->kv[i].in_use&&amni_etcd_eq(ctx->kv[i].key,key))return &ctx->kv[i];
    return 0;
}
int amni_etcd_put(amni_etcd_ctx_t* ctx, const char* key, const char* val){
    if(!ctx||!key||!val)return 0;
    if(!key[0]){ctx->rejected_empty_key++;return 0;}
    ctx->revision++;
    amni_etcd_kv_t* e=amni_etcd_find(ctx,key);
    if(e){
        amni_etcd_cpy(e->val,val,AMNI_ETCD_VAL_MAX);
        e->mod_revision=ctx->revision;
        ctx->puts++;
        return 1;
    }
    for(uint32_t i=0;i<AMNI_ETCD_KV_MAX;i++){
        if(!ctx->kv[i].in_use){
            amni_etcd_kv_t* k=&ctx->kv[i];
            memset(k,0,sizeof(*k));
            k->in_use=1u;k->mod_revision=ctx->revision;
            amni_etcd_cpy(k->key,key,AMNI_ETCD_KEY_MAX);
            amni_etcd_cpy(k->val,val,AMNI_ETCD_VAL_MAX);
            ctx->puts++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_etcd_get(amni_etcd_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    amni_etcd_kv_t* e=amni_etcd_find(ctx,key);
    if(!e){ctx->rejected_missing++;return 0;}
    ctx->gets++;return 1;
}
int amni_etcd_cas(amni_etcd_ctx_t* ctx, const char* key, uint64_t expected_rev, const char* new_val){
    if(!ctx||!key||!new_val)return 0;
    amni_etcd_kv_t* e=amni_etcd_find(ctx,key);
    if(!e){ctx->rejected_missing++;return 0;}
    if(e->mod_revision!=expected_rev){ctx->rejected_cas_mismatch++;return 0;}
    ctx->revision++;
    amni_etcd_cpy(e->val,new_val,AMNI_ETCD_VAL_MAX);
    e->mod_revision=ctx->revision;
    ctx->cas_ok++;
    return 1;
}
int amni_etcd_del(amni_etcd_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    amni_etcd_kv_t* e=amni_etcd_find(ctx,key);
    if(!e){ctx->rejected_missing++;return 0;}
    e->in_use=0u;ctx->dels++;return 1;
}
