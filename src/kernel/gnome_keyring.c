#include <string.h>
#include "amni_core/gnome_keyring.h"
static void amni_gk_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gk_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_gk_init(amni_gk_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
void amni_gk_lock(amni_gk_ctx_t* ctx){if(ctx){ctx->locked=1u;ctx->locks++;}}
void amni_gk_unlock(amni_gk_ctx_t* ctx){if(ctx){ctx->locked=0u;ctx->unlocks++;}}
uint32_t amni_gk_store(amni_gk_ctx_t* ctx, uint32_t type, const char* label, const char* secret){
    if(!ctx||!label||!secret)return 0u;
    if(ctx->locked){ctx->rejected_locked++;return 0u;}
    if(type>AMNI_GK_TYPE_KEY){ctx->rejected_bad_type++;return 0u;}
    for(uint32_t i=0;i<AMNI_GK_MAX;i++)
        if(ctx->items[i].in_use&&amni_gk_eq(ctx->items[i].label,label)){ctx->rejected_dup_label++;return 0u;}
    for(uint32_t i=0;i<AMNI_GK_MAX;i++){
        if(!ctx->items[i].in_use){
            amni_gk_item_t* it=&ctx->items[i];
            memset(it,0,sizeof(*it));
            it->in_use=1u;it->id=ctx->next_id++;it->type=type;
            amni_gk_cpy(it->label,label,AMNI_GK_LABEL_MAX);
            amni_gk_cpy(it->secret,secret,AMNI_GK_SECRET_MAX);
            ctx->stores++;
            return it->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
const char* amni_gk_fetch(amni_gk_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    if(ctx->locked){ctx->rejected_locked++;return 0;}
    for(uint32_t i=0;i<AMNI_GK_MAX;i++)if(ctx->items[i].in_use&&ctx->items[i].id==id){ctx->fetches++;return ctx->items[i].secret;}
    ctx->rejected_unknown++;return 0;
}
int amni_gk_delete(amni_gk_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    if(ctx->locked){ctx->rejected_locked++;return 0;}
    for(uint32_t i=0;i<AMNI_GK_MAX;i++)if(ctx->items[i].in_use&&ctx->items[i].id==id){ctx->items[i].in_use=0u;ctx->deletes++;return 1;}
    ctx->rejected_unknown++;return 0;
}
uint32_t amni_gk_count(const amni_gk_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_GK_MAX;i++)if(ctx->items[i].in_use)n++;
    return n;
}
