#include <string.h>
#include "amni_core/settings.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static int starts_with(const char* s, const char* prefix){
    uint32_t i=0u;
    for(;prefix[i];i++)if(s[i]!=prefix[i])return 0;
    return 1;
}
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
amni_setting_t* amni_settings_find(amni_settings_ctx_t* ctx, const char* key){
    if(!ctx||!key)return 0;
    for(uint32_t i=0;i<AMNI_SETTINGS_MAX;i++)if(ctx->entries[i].in_use&&sceq(ctx->entries[i].key,key))return &ctx->entries[i];
    return 0;
}
static amni_setting_t* alloc_or_find(amni_settings_ctx_t* ctx, const char* key, uint32_t type){
    amni_setting_t* e=amni_settings_find(ctx,key);
    if(e){e->type=type;return e;}
    if(ctx->entry_count>=AMNI_SETTINGS_MAX)return 0;
    for(uint32_t i=0;i<AMNI_SETTINGS_MAX;i++){
        if(ctx->entries[i].in_use)continue;
        e=&ctx->entries[i];
        memset(e,0,sizeof(*e));
        e->in_use=1u;
        e->type=type;
        copy_str(e->key,key,AMNI_SETTINGS_KEY_MAX);
        ctx->entry_count++;
        return e;
    }
    return 0;
}
static void notify(amni_settings_ctx_t* ctx, const amni_setting_t* e){
    for(uint32_t i=0;i<AMNI_SETTINGS_WATCHERS;i++){
        amni_setting_watcher_t* w=&ctx->watchers[i];
        if(!w->in_use||!w->fn)continue;
        if(w->prefix[0]&&!starts_with(e->key,w->prefix))continue;
        w->fn(e->key,&e->value,w->priv);
        ctx->notify_calls++;
    }
}
void amni_settings_init(amni_settings_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->generation_seq=1u;
}
int amni_settings_set_bool(amni_settings_ctx_t* ctx, const char* key, int value){
    if(!ctx||!key||!key[0])return 0;
    amni_setting_t* e=alloc_or_find(ctx,key,AMNI_SETTINGS_TYPE_BOOL);
    if(!e)return 0;
    e->value.u=value?1u:0u;
    e->generation=++ctx->generation_seq;
    ctx->sets++;
    notify(ctx,e);
    return 1;
}
int amni_settings_set_int(amni_settings_ctx_t* ctx, const char* key, int32_t value){
    if(!ctx||!key||!key[0])return 0;
    amni_setting_t* e=alloc_or_find(ctx,key,AMNI_SETTINGS_TYPE_INT);
    if(!e)return 0;
    e->value.i=value;
    e->generation=++ctx->generation_seq;
    ctx->sets++;
    notify(ctx,e);
    return 1;
}
int amni_settings_set_uint(amni_settings_ctx_t* ctx, const char* key, uint32_t value){
    if(!ctx||!key||!key[0])return 0;
    amni_setting_t* e=alloc_or_find(ctx,key,AMNI_SETTINGS_TYPE_UINT);
    if(!e)return 0;
    e->value.u=value;
    e->generation=++ctx->generation_seq;
    ctx->sets++;
    notify(ctx,e);
    return 1;
}
int amni_settings_set_str(amni_settings_ctx_t* ctx, const char* key, const char* value){
    if(!ctx||!key||!key[0]||!value)return 0;
    amni_setting_t* e=alloc_or_find(ctx,key,AMNI_SETTINGS_TYPE_STR);
    if(!e)return 0;
    copy_str(e->value.s,value,AMNI_SETTINGS_STR_MAX);
    e->generation=++ctx->generation_seq;
    ctx->sets++;
    notify(ctx,e);
    return 1;
}
int amni_settings_set_color(amni_settings_ctx_t* ctx, const char* key, uint32_t argb){
    if(!ctx||!key||!key[0])return 0;
    amni_setting_t* e=alloc_or_find(ctx,key,AMNI_SETTINGS_TYPE_COLOR);
    if(!e)return 0;
    e->value.u=argb;
    e->generation=++ctx->generation_seq;
    ctx->sets++;
    notify(ctx,e);
    return 1;
}
static int get_typed(amni_settings_ctx_t* ctx, const char* key, uint32_t want){
    amni_setting_t* e=amni_settings_find(ctx,key);
    if(!e)return 0;
    ctx->gets++;
    if(e->type!=want){ctx->type_mismatches++;return 0;}
    return 1;
}
int amni_settings_get_bool(amni_settings_ctx_t* ctx, const char* key, int* out){
    if(!out||!get_typed(ctx,key,AMNI_SETTINGS_TYPE_BOOL))return 0;
    *out=(int)amni_settings_find(ctx,key)->value.u;
    return 1;
}
int amni_settings_get_int(amni_settings_ctx_t* ctx, const char* key, int32_t* out){
    if(!out||!get_typed(ctx,key,AMNI_SETTINGS_TYPE_INT))return 0;
    *out=amni_settings_find(ctx,key)->value.i;
    return 1;
}
int amni_settings_get_uint(amni_settings_ctx_t* ctx, const char* key, uint32_t* out){
    if(!out||!get_typed(ctx,key,AMNI_SETTINGS_TYPE_UINT))return 0;
    *out=amni_settings_find(ctx,key)->value.u;
    return 1;
}
int amni_settings_get_str(amni_settings_ctx_t* ctx, const char* key, char* out, uint32_t out_size){
    if(!out||out_size==0u||!get_typed(ctx,key,AMNI_SETTINGS_TYPE_STR))return 0;
    copy_str(out,amni_settings_find(ctx,key)->value.s,out_size);
    return 1;
}
int amni_settings_get_color(amni_settings_ctx_t* ctx, const char* key, uint32_t* out){
    if(!out||!get_typed(ctx,key,AMNI_SETTINGS_TYPE_COLOR))return 0;
    *out=amni_settings_find(ctx,key)->value.u;
    return 1;
}
int amni_settings_watch(amni_settings_ctx_t* ctx, const char* prefix, amni_setting_watch_fn fn, void* priv){
    if(!ctx||!fn)return 0;
    if(ctx->watcher_count>=AMNI_SETTINGS_WATCHERS)return 0;
    for(uint32_t i=0;i<AMNI_SETTINGS_WATCHERS;i++){
        if(ctx->watchers[i].in_use)continue;
        amni_setting_watcher_t* w=&ctx->watchers[i];
        memset(w,0,sizeof(*w));
        w->in_use=1u;
        w->fn=fn;
        w->priv=priv;
        copy_str(w->prefix,prefix?prefix:"",AMNI_SETTINGS_KEY_MAX);
        ctx->watcher_count++;
        return 1;
    }
    return 0;
}
int amni_settings_clear(amni_settings_ctx_t* ctx, const char* key){
    amni_setting_t* e=amni_settings_find(ctx,key);
    if(!e)return 0;
    e->in_use=0u;
    if(ctx->entry_count>0u)ctx->entry_count--;
    return 1;
}
