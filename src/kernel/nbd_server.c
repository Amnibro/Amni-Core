#include <string.h>
#include "amni_core/nbd_server.h"
static void amni_nbd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_nbd_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_nbd_init(amni_nbd_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static amni_nbd_export_t* amni_nbd_find(amni_nbd_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_NBD_EXPORT_MAX;i++)if(ctx->exports[i].in_use&&amni_nbd_eq(ctx->exports[i].name,name))return &ctx->exports[i];
    return 0;
}
int amni_nbd_add(amni_nbd_ctx_t* ctx, const char* name, uint64_t size_bytes, uint32_t read_only){
    if(!ctx||!name||!name[0])return 0;
    if(amni_nbd_find(ctx,name)){ctx->rejected_dup_name++;return 0;}
    for(uint32_t i=0;i<AMNI_NBD_EXPORT_MAX;i++){
        if(!ctx->exports[i].in_use){
            amni_nbd_export_t* e=&ctx->exports[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->size_bytes=size_bytes;e->read_only=read_only?1u:0u;
            amni_nbd_cpy(e->name,name,AMNI_NBD_NAME_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_nbd_connect(amni_nbd_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_nbd_export_t* e=amni_nbd_find(ctx,name);
    if(!e){ctx->rejected_unknown++;return 0;}
    e->connected=1u;ctx->connects++;return 1;
}
int amni_nbd_disconnect(amni_nbd_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    amni_nbd_export_t* e=amni_nbd_find(ctx,name);
    if(!e){ctx->rejected_unknown++;return 0;}
    e->connected=0u;ctx->disconnects++;return 1;
}
int amni_nbd_read(amni_nbd_ctx_t* ctx, const char* name, uint64_t bytes){
    if(!ctx||!name)return 0;
    amni_nbd_export_t* e=amni_nbd_find(ctx,name);
    if(!e){ctx->rejected_unknown++;return 0;}
    e->bytes_read+=bytes;ctx->reads++;return 1;
}
int amni_nbd_write(amni_nbd_ctx_t* ctx, const char* name, uint64_t bytes){
    if(!ctx||!name)return 0;
    amni_nbd_export_t* e=amni_nbd_find(ctx,name);
    if(!e){ctx->rejected_unknown++;return 0;}
    if(e->read_only){ctx->rejected_readonly_write++;return 0;}
    e->bytes_written+=bytes;ctx->writes++;return 1;
}
uint32_t amni_nbd_count(const amni_nbd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NBD_EXPORT_MAX;i++)if(ctx->exports[i].in_use)n++;
    return n;
}
