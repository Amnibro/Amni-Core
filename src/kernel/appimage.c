#include <string.h>
#include "amni_core/appimage.h"
static int amni_appimage_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_appimage_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_appimage_init(amni_appimage_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_appimage_entry_t* amni_appimage_find(amni_appimage_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_APPIMAGE_MAX;i++)if(ctx->images[i].in_use&&amni_appimage_streq(ctx->images[i].path,path))return &ctx->images[i];
    return 0;
}
int amni_appimage_register(amni_appimage_ctx_t* ctx, const char* path, const char* name, uint64_t size_bytes, uint32_t integrity_ok){
    if(!ctx||!path||!name||!path[0]||!name[0])return 0;
    if(amni_appimage_find(ctx,path)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_APPIMAGE_MAX;i++){
        if(!ctx->images[i].in_use){
            amni_appimage_entry_t* e=&ctx->images[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->integrity_ok=integrity_ok?1u:0u;
            e->size_bytes=size_bytes;
            amni_appimage_strcpy(e->path,path,AMNI_APPIMAGE_PATH_MAX);
            amni_appimage_strcpy(e->name,name,AMNI_APPIMAGE_NAME_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_appimage_unregister(amni_appimage_ctx_t* ctx, const char* path){
    amni_appimage_entry_t* e=amni_appimage_find(ctx,path);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(e,0,sizeof(*e));
    ctx->unregisters++;
    return 1;
}
int amni_appimage_exec(amni_appimage_ctx_t* ctx, const char* path){
    amni_appimage_entry_t* e=amni_appimage_find(ctx,path);
    if(!e){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!e->integrity_ok){ctx->rejected_integrity++;return 0;}
    e->exec_count++;
    ctx->execs++;
    return 1;
}
uint32_t amni_appimage_count(const amni_appimage_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_APPIMAGE_MAX;i++)if(ctx->images[i].in_use)n++;
    return n;
}
