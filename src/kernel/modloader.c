#include <string.h>
#include "amni_core/modloader.h"
static int amni_mod_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_mod_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mod_init(amni_mod_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_mod_t* amni_mod_find(amni_mod_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_MOD_MAX;i++)if(ctx->mods[i].in_use&&ctx->mods[i].id==id)return &ctx->mods[i];
    return 0;
}
amni_mod_t* amni_mod_find_name(amni_mod_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_MOD_MAX;i++)if(ctx->mods[i].in_use&&amni_mod_streq(ctx->mods[i].name,name))return &ctx->mods[i];
    return 0;
}
uint32_t amni_mod_load(amni_mod_ctx_t* ctx, const char* name, const char* version, uint64_t size){
    if(!ctx||!name||!name[0])return 0u;
    if(amni_mod_find_name(ctx,name)){ctx->rejected_dup++;return 0u;}
    for(uint32_t i=0;i<AMNI_MOD_MAX;i++){
        if(!ctx->mods[i].in_use){
            amni_mod_t* m=&ctx->mods[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;
            m->id=ctx->next_id++;
            amni_mod_strcpy(m->name,name,AMNI_MOD_NAME_MAX);
            if(version)amni_mod_strcpy(m->version,version,AMNI_MOD_VERSION_MAX);
            m->size=size;
            ctx->loads++;
            return m->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_mod_ref(amni_mod_ctx_t* ctx, uint32_t id){
    amni_mod_t* m=amni_mod_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_not_found++;return 0;}
    m->ref_count++;
    return 1;
}
int amni_mod_unref(amni_mod_ctx_t* ctx, uint32_t id){
    amni_mod_t* m=amni_mod_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_not_found++;return 0;}
    if(m->ref_count==0u)return 0;
    m->ref_count--;
    return 1;
}
int amni_mod_lock(amni_mod_ctx_t* ctx, uint32_t id){
    amni_mod_t* m=amni_mod_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_not_found++;return 0;}
    m->locked=1u;
    return 1;
}
int amni_mod_unload(amni_mod_ctx_t* ctx, uint32_t id){
    amni_mod_t* m=amni_mod_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_not_found++;return 0;}
    if(m->locked){ctx->rejected_locked++;return 0;}
    if(m->ref_count>0u){ctx->rejected_in_use++;return 0;}
    memset(m,0,sizeof(*m));
    ctx->unloads++;
    return 1;
}
uint32_t amni_mod_count(const amni_mod_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MOD_MAX;i++)if(ctx->mods[i].in_use)n++;
    return n;
}
