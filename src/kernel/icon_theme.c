#include <string.h>
#include "amni_core/icon_theme.h"
static int amni_icon_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_icon_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_icon_init(amni_icon_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
static amni_icon_theme_t* amni_icon_theme_find(amni_icon_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_ICON_THEME_MAX;i++)if(ctx->themes[i].in_use&&ctx->themes[i].id==id)return &ctx->themes[i];
    return 0;
}
uint32_t amni_icon_theme_register(amni_icon_ctx_t* ctx, const char* name, int is_fallback){
    if(!ctx||!name||!name[0])return 0u;
    for(uint32_t i=0;i<AMNI_ICON_THEME_MAX;i++){
        if(!ctx->themes[i].in_use){
            amni_icon_theme_t* t=&ctx->themes[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;
            t->id=ctx->next_id++;
            amni_icon_strcpy(t->name,name,AMNI_ICON_NAME_MAX);
            t->is_fallback=is_fallback?1u:0u;
            if(is_fallback)ctx->fallback_theme_id=t->id;
            if(ctx->active_theme_id==0u&&!is_fallback)ctx->active_theme_id=t->id;
            return t->id;
        }
    }
    return 0u;
}
int amni_icon_set_active(amni_icon_ctx_t* ctx, uint32_t theme_id){
    if(!amni_icon_theme_find(ctx,theme_id))return 0;
    ctx->active_theme_id=theme_id;
    return 1;
}
int amni_icon_add(amni_icon_ctx_t* ctx, uint32_t theme_id, const char* name, uint32_t size, const char* path){
    amni_icon_theme_t* t=amni_icon_theme_find(ctx,theme_id);
    if(!t||!name||!name[0]||size==0u||!path||!path[0])return 0;
    for(uint32_t i=0;i<AMNI_ICON_MAX;i++){
        amni_icon_entry_t* e=&t->icons[i];
        if(e->in_use&&e->size==size&&amni_icon_streq(e->name,name)){
            amni_icon_strcpy(e->path,path,AMNI_ICON_PATH_MAX);
            return 1;
        }
    }
    for(uint32_t i=0;i<AMNI_ICON_MAX;i++){
        amni_icon_entry_t* e=&t->icons[i];
        if(!e->in_use){
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            amni_icon_strcpy(e->name,name,AMNI_ICON_NAME_MAX);
            amni_icon_strcpy(e->path,path,AMNI_ICON_PATH_MAX);
            e->size=size;
            return 1;
        }
    }
    return 0;
}
static const amni_icon_entry_t* amni_icon_lookup_in(const amni_icon_theme_t* t, const char* name, uint32_t size){
    if(!t||!t->in_use)return 0;
    for(uint32_t i=0;i<AMNI_ICON_MAX;i++){
        const amni_icon_entry_t* e=&t->icons[i];
        if(e->in_use&&e->size==size&&amni_icon_streq(e->name,name))return e;
    }
    return 0;
}
const amni_icon_entry_t* amni_icon_lookup(amni_icon_ctx_t* ctx, const char* name, uint32_t size){
    if(!ctx||!name||!name[0]||size==0u)return 0;
    ctx->lookups++;
    amni_icon_theme_t* active=amni_icon_theme_find(ctx,ctx->active_theme_id);
    const amni_icon_entry_t* hit=amni_icon_lookup_in(active,name,size);
    if(hit){ctx->hits_active++;return hit;}
    amni_icon_theme_t* fallback=amni_icon_theme_find(ctx,ctx->fallback_theme_id);
    if(fallback&&fallback!=active){
        hit=amni_icon_lookup_in(fallback,name,size);
        if(hit){ctx->hits_fallback++;return hit;}
    }
    ctx->misses++;
    return 0;
}
