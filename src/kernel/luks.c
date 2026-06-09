#include <string.h>
#include "amni_core/luks.h"
static int amni_luks_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_luks_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint64_t amni_luks_hash(const char* s){
    uint64_t h=0xcbf29ce484222325ull;
    while(*s){h^=(uint64_t)(uint8_t)*s++;h*=0x100000001b3ull;}
    return h;
}
void amni_luks_init(amni_luks_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_luks_vol_t* amni_luks_find_dev(amni_luks_ctx_t* ctx, const char* device){
    if(!ctx||!device)return 0;
    for(uint32_t i=0;i<AMNI_LUKS_MAX;i++)if(ctx->vols[i].in_use&&amni_luks_streq(ctx->vols[i].device,device))return &ctx->vols[i];
    return 0;
}
static amni_luks_vol_t* amni_luks_find_name(amni_luks_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_LUKS_MAX;i++)if(ctx->vols[i].in_use&&amni_luks_streq(ctx->vols[i].name,name))return &ctx->vols[i];
    return 0;
}
int amni_luks_add(amni_luks_ctx_t* ctx, const char* device, const char* name, const char* passphrase){
    if(!ctx||!device||!name||!passphrase||!device[0]||!name[0]||!passphrase[0])return 0;
    if(amni_luks_find_dev(ctx,device)){ctx->rejected_dup_device++;return 0;}
    if(amni_luks_find_name(ctx,name)){ctx->rejected_dup_name++;return 0;}
    for(uint32_t i=0;i<AMNI_LUKS_MAX;i++){
        if(!ctx->vols[i].in_use){
            amni_luks_vol_t* v=&ctx->vols[i];
            memset(v,0,sizeof(*v));
            v->in_use=1u;
            v->unlocked=0u;
            v->pass_hash=amni_luks_hash(passphrase);
            amni_luks_strcpy(v->device,device,AMNI_LUKS_DEV_MAX);
            amni_luks_strcpy(v->name,name,AMNI_LUKS_NAME_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_luks_remove(amni_luks_ctx_t* ctx, const char* device){
    amni_luks_vol_t* v=amni_luks_find_dev(ctx,device);
    if(!v){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(v,0,sizeof(*v));
    ctx->removes++;
    return 1;
}
int amni_luks_unlock(amni_luks_ctx_t* ctx, const char* device, const char* passphrase){
    if(!ctx||!passphrase)return 0;
    amni_luks_vol_t* v=amni_luks_find_dev(ctx,device);
    if(!v){ctx->rejected_unknown++;return 0;}
    if(v->unlocked){ctx->rejected_already_unlocked++;return 0;}
    if(v->pass_hash!=amni_luks_hash(passphrase)){ctx->rejected_bad_pass++;return 0;}
    v->unlocked=1u;
    ctx->unlocks++;
    return 1;
}
int amni_luks_lock(amni_luks_ctx_t* ctx, const char* device){
    amni_luks_vol_t* v=amni_luks_find_dev(ctx,device);
    if(!v){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!v->unlocked){ctx->rejected_already_locked++;return 0;}
    v->unlocked=0u;
    ctx->locks++;
    return 1;
}
uint32_t amni_luks_count(const amni_luks_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_LUKS_MAX;i++)if(ctx->vols[i].in_use)n++;
    return n;
}
uint32_t amni_luks_unlocked_count(const amni_luks_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_LUKS_MAX;i++)if(ctx->vols[i].in_use&&ctx->vols[i].unlocked)n++;
    return n;
}
