#include <string.h>
#include "amni_core/gsettings.h"
static int amni_gset_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_gset_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gset_path_ok(const char* k){return k&&k[0]=='/';}
void amni_gset_init(amni_gset_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_gset_entry_t* amni_gset_find(amni_gset_ctx_t* ctx, const char* key){
    for(uint32_t i=0;i<AMNI_GSET_MAX;i++)if(ctx->entries[i].in_use&&amni_gset_streq(ctx->entries[i].key,key))return &ctx->entries[i];
    return 0;
}
static amni_gset_entry_t* amni_gset_alloc(amni_gset_ctx_t* ctx, const char* key, uint32_t type){
    amni_gset_entry_t* e=amni_gset_find(ctx,key);
    if(e){
        if(e->type!=type){ctx->rejected_type_mismatch++;return 0;}
        return e;
    }
    for(uint32_t i=0;i<AMNI_GSET_MAX;i++){
        if(!ctx->entries[i].in_use){
            e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->type=type;
            amni_gset_strcpy(e->key,key,AMNI_GSET_KEY_MAX);
            return e;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_gset_set_bool(amni_gset_ctx_t* ctx, const char* key, uint32_t val){
    if(!ctx||!amni_gset_path_ok(key)){if(ctx)ctx->rejected_bad_path++;return 0;}
    amni_gset_entry_t* e=amni_gset_alloc(ctx,key,AMNI_GSET_TYPE_BOOL);
    if(!e)return 0;
    e->ival=val?1:0;ctx->sets++;return 1;
}
int amni_gset_set_int(amni_gset_ctx_t* ctx, const char* key, int64_t val){
    if(!ctx||!amni_gset_path_ok(key)){if(ctx)ctx->rejected_bad_path++;return 0;}
    amni_gset_entry_t* e=amni_gset_alloc(ctx,key,AMNI_GSET_TYPE_INT);
    if(!e)return 0;
    e->ival=val;ctx->sets++;return 1;
}
int amni_gset_set_string(amni_gset_ctx_t* ctx, const char* key, const char* val){
    if(!ctx||!amni_gset_path_ok(key)||!val){if(ctx)ctx->rejected_bad_path++;return 0;}
    amni_gset_entry_t* e=amni_gset_alloc(ctx,key,AMNI_GSET_TYPE_STRING);
    if(!e)return 0;
    amni_gset_strcpy(e->sval,val,AMNI_GSET_STR_MAX);ctx->sets++;return 1;
}
int amni_gset_get_bool(amni_gset_ctx_t* ctx, const char* key, uint32_t* out){
    if(!ctx||!key||!out)return 0;
    amni_gset_entry_t* e=amni_gset_find(ctx,key);
    if(!e){ctx->rejected_unknown++;return 0;}
    if(e->type!=AMNI_GSET_TYPE_BOOL){ctx->rejected_type_mismatch++;return 0;}
    *out=(uint32_t)(e->ival!=0);ctx->gets++;return 1;
}
int amni_gset_get_int(amni_gset_ctx_t* ctx, const char* key, int64_t* out){
    if(!ctx||!key||!out)return 0;
    amni_gset_entry_t* e=amni_gset_find(ctx,key);
    if(!e){ctx->rejected_unknown++;return 0;}
    if(e->type!=AMNI_GSET_TYPE_INT){ctx->rejected_type_mismatch++;return 0;}
    *out=e->ival;ctx->gets++;return 1;
}
int amni_gset_get_string(amni_gset_ctx_t* ctx, const char* key, const char** out){
    if(!ctx||!key||!out)return 0;
    amni_gset_entry_t* e=amni_gset_find(ctx,key);
    if(!e){ctx->rejected_unknown++;return 0;}
    if(e->type!=AMNI_GSET_TYPE_STRING){ctx->rejected_type_mismatch++;return 0;}
    *out=e->sval;ctx->gets++;return 1;
}
int amni_gset_reset(amni_gset_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    amni_gset_entry_t* e=amni_gset_find(ctx,key);
    if(!e){ctx->rejected_unknown++;return 0;}
    memset(e,0,sizeof(*e));ctx->resets++;return 1;
}
uint32_t amni_gset_count(const amni_gset_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GSET_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
