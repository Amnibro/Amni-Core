#include <string.h>
#include "amni_core/tracker.h"
static void amni_tr_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_tr_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_tr_init(amni_tr_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_tr_index(amni_tr_ctx_t* ctx, const char* path, const char* ext, uint64_t size, uint64_t mtime){
    if(!ctx||!path||!ext)return 0;
    if(!path[0]){ctx->rejected_empty_path++;return 0;}
    for(uint32_t i=0;i<AMNI_TR_MAX;i++)
        if(ctx->entries[i].in_use&&amni_tr_eq(ctx->entries[i].path,path)){ctx->rejected_dup_path++;return 0;}
    for(uint32_t i=0;i<AMNI_TR_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_tr_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->size_bytes=size;e->mtime=mtime;
            amni_tr_cpy(e->path,path,AMNI_TR_PATH_MAX);
            amni_tr_cpy(e->ext,ext,AMNI_TR_EXT_MAX);
            ctx->indexes++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_tr_remove(amni_tr_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_TR_MAX;i++){
        if(ctx->entries[i].in_use&&amni_tr_eq(ctx->entries[i].path,path)){
            ctx->entries[i].in_use=0u;ctx->removes++;return 1;
        }
    }
    ctx->rejected_unknown++;return 0;
}
uint32_t amni_tr_count_ext(amni_tr_ctx_t* ctx, const char* ext){
    if(!ctx||!ext)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TR_MAX;i++)if(ctx->entries[i].in_use&&amni_tr_eq(ctx->entries[i].ext,ext))n++;
    ctx->lookups++;return n;
}
uint32_t amni_tr_count(const amni_tr_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TR_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
