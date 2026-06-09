#include <string.h>
#include "amni_core/keyring.h"
static int str_eq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;
    return a[i]==b[i];
}
static amni_keyring_collection_t* col_find(amni_keyring_ctx_t* ctx, uint32_t id){
    if(id==0u)return 0;
    for(uint32_t i=0;i<AMNI_KEYRING_COLLECTIONS_MAX;i++)if(ctx->collections[i].in_use&&ctx->collections[i].id==id)return &ctx->collections[i];
    return 0;
}
void amni_keyring_init(amni_keyring_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_keyring_collection_create(amni_keyring_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0u;
    for(uint32_t i=0;i<AMNI_KEYRING_COLLECTIONS_MAX;i++){
        if(!ctx->collections[i].in_use){
            amni_keyring_collection_t* c=&ctx->collections[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;
            c->id=ctx->next_id++;
            uint32_t k=0u;
            for(;k<AMNI_KEYRING_NAME_MAX-1u&&name[k];k++)c->name[k]=name[k];
            c->name[k]='\0';
            return c->id;
        }
    }
    return 0u;
}
int amni_keyring_unlock(amni_keyring_ctx_t* ctx, uint32_t collection_id){
    amni_keyring_collection_t* c=col_find(ctx,collection_id);
    if(!c)return 0;
    c->unlocked=1u;
    return 1;
}
int amni_keyring_lock(amni_keyring_ctx_t* ctx, uint32_t collection_id){
    amni_keyring_collection_t* c=col_find(ctx,collection_id);
    if(!c)return 0;
    c->unlocked=0u;
    return 1;
}
uint32_t amni_keyring_store(amni_keyring_ctx_t* ctx, uint32_t collection_id, const char* label, const uint8_t* secret, uint32_t secret_len){
    if(!ctx||!label||!secret)return 0u;
    amni_keyring_collection_t* c=col_find(ctx,collection_id);
    if(!c||!c->unlocked){if(c==0)return 0u;ctx->rejected_locked++;return 0u;}
    if(secret_len==0u){ctx->rejected_empty++;return 0u;}
    if(secret_len>AMNI_KEYRING_SECRET_MAX){ctx->rejected_oversize++;return 0u;}
    for(uint32_t i=0;i<AMNI_KEYRING_ITEMS_MAX;i++){
        if(ctx->items[i].in_use&&ctx->items[i].collection_id==collection_id&&str_eq(ctx->items[i].label,label)){ctx->rejected_duplicate++;return 0u;}
    }
    for(uint32_t i=0;i<AMNI_KEYRING_ITEMS_MAX;i++){
        if(!ctx->items[i].in_use){
            amni_keyring_item_t* it=&ctx->items[i];
            memset(it,0,sizeof(*it));
            it->in_use=1u;
            it->id=ctx->next_id++;
            it->collection_id=collection_id;
            uint32_t k=0u;
            for(;k<AMNI_KEYRING_NAME_MAX-1u&&label[k];k++)it->label[k]=label[k];
            it->label[k]='\0';
            memcpy(it->secret,secret,secret_len);
            it->secret_len=secret_len;
            ctx->stored++;
            return it->id;
        }
    }
    return 0u;
}
int amni_keyring_lookup(amni_keyring_ctx_t* ctx, uint32_t collection_id, const char* label, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!label||!out)return 0;
    amni_keyring_collection_t* c=col_find(ctx,collection_id);
    if(!c)return 0;
    if(!c->unlocked){ctx->rejected_locked++;return 0;}
    for(uint32_t i=0;i<AMNI_KEYRING_ITEMS_MAX;i++){
        amni_keyring_item_t* it=&ctx->items[i];
        if(it->in_use&&it->collection_id==collection_id&&str_eq(it->label,label)){
            if(it->secret_len>cap)return 0;
            memcpy(out,it->secret,it->secret_len);
            if(out_len)*out_len=it->secret_len;
            ctx->retrieved++;
            return 1;
        }
    }
    return 0;
}
int amni_keyring_delete(amni_keyring_ctx_t* ctx, uint32_t item_id){
    if(!ctx||item_id==0u)return 0;
    for(uint32_t i=0;i<AMNI_KEYRING_ITEMS_MAX;i++){
        amni_keyring_item_t* it=&ctx->items[i];
        if(it->in_use&&it->id==item_id){memset(it,0,sizeof(*it));return 1;}
    }
    return 0;
}
