#include <string.h>
#include "amni_core/mime_db.h"
static char amni_mimedb_lower(char c){return (c>='A'&&c<='Z')?(char)(c+32):c;}
static int amni_mimedb_streq_ci(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&amni_mimedb_lower(a[i])==amni_mimedb_lower(b[i]))i++;
    return a[i]==0&&b[i]==0;
}
static int amni_mimedb_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_mimedb_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mimedb_init(amni_mimedb_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_mimedb_register(amni_mimedb_ctx_t* ctx, const char* ext, const char* mime){
    if(!ctx||!ext||!ext[0]||!mime||!mime[0])return 0u;
    for(uint32_t i=0;i<AMNI_MIMEDB_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_mimedb_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_mimedb_strcpy(e->ext,ext,AMNI_MIMEDB_EXT_MAX);
            amni_mimedb_strcpy(e->mime,mime,AMNI_MIMEDB_TYPE_MAX);
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
amni_mimedb_entry_t* amni_mimedb_lookup_ext(amni_mimedb_ctx_t* ctx, const char* ext){
    if(!ctx||!ext)return 0;
    ctx->lookups++;
    for(uint32_t i=0;i<AMNI_MIMEDB_MAX;i++)if(ctx->entries[i].in_use&&amni_mimedb_streq_ci(ctx->entries[i].ext,ext))return &ctx->entries[i];
    ctx->lookups_miss++;
    return 0;
}
amni_mimedb_entry_t* amni_mimedb_lookup_mime(amni_mimedb_ctx_t* ctx, const char* mime){
    if(!ctx||!mime)return 0;
    for(uint32_t i=0;i<AMNI_MIMEDB_MAX;i++)if(ctx->entries[i].in_use&&amni_mimedb_streq(ctx->entries[i].mime,mime))return &ctx->entries[i];
    return 0;
}
int amni_mimedb_set_default_app(amni_mimedb_ctx_t* ctx, const char* mime, uint32_t app_id){
    amni_mimedb_entry_t* e=amni_mimedb_lookup_mime(ctx,mime);
    if(!e){if(ctx)ctx->rejected_unknown_mime++;return 0;}
    e->default_app=app_id;
    return 1;
}
uint32_t amni_mimedb_default_app_for_path(amni_mimedb_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0u;
    int dot=-1;
    for(int i=0;path[i];i++)if(path[i]=='.')dot=i;
    if(dot<0)return 0u;
    amni_mimedb_entry_t* e=amni_mimedb_lookup_ext(ctx,path+dot+1);
    return e?e->default_app:0u;
}
