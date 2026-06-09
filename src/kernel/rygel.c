#include <string.h>
#include "amni_core/rygel.h"
static int amni_rygel_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_rygel_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_rygel_init(amni_rygel_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_rygel_media_t* amni_rygel_find(amni_rygel_ctx_t* ctx, const char* id){
    if(!ctx||!id)return 0;
    for(uint32_t i=0;i<AMNI_RYGEL_MAX;i++)if(ctx->items[i].in_use&&amni_rygel_streq(ctx->items[i].id,id))return &ctx->items[i];
    return 0;
}
int amni_rygel_share(amni_rygel_ctx_t* ctx, const char* id, const char* title, const char* path, uint32_t kind, uint64_t size_bytes){
    if(!ctx||!id||!title||!path||!id[0])return 0;
    if(!path[0]){ctx->rejected_empty_path++;return 0;}
    if(kind>AMNI_RYGEL_KIND_IMAGE){ctx->rejected_bad_kind++;return 0;}
    if(amni_rygel_find(ctx,id)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_RYGEL_MAX;i++){
        if(!ctx->items[i].in_use){
            amni_rygel_media_t* m=&ctx->items[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->kind=kind;m->size_bytes=size_bytes;
            amni_rygel_strcpy(m->id,id,AMNI_RYGEL_ID_MAX);
            amni_rygel_strcpy(m->title,title,AMNI_RYGEL_TITLE_MAX);
            amni_rygel_strcpy(m->path,path,AMNI_RYGEL_PATH_MAX);
            ctx->shares++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_rygel_unshare(amni_rygel_ctx_t* ctx, const char* id){
    amni_rygel_media_t* m=amni_rygel_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(m,0,sizeof(*m));
    ctx->unshares++;
    return 1;
}
int amni_rygel_play(amni_rygel_ctx_t* ctx, const char* id){
    amni_rygel_media_t* m=amni_rygel_find(ctx,id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    m->serves++;ctx->plays++;return 1;
}
uint32_t amni_rygel_count(const amni_rygel_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_RYGEL_MAX;i++)if(ctx->items[i].in_use)n++;
    return n;
}
uint32_t amni_rygel_count_kind(const amni_rygel_ctx_t* ctx, uint32_t kind){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_RYGEL_MAX;i++)if(ctx->items[i].in_use&&ctx->items[i].kind==kind)n++;
    return n;
}
