#include <string.h>
#include "amni_core/thumbnailer.h"
static int amni_thumb_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_thumb_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_thumb_init(amni_thumb_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
void amni_thumb_advance(amni_thumb_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
amni_thumb_entry_t* amni_thumb_find(amni_thumb_ctx_t* ctx, const char* path, uint32_t size){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_THUMB_MAX;i++){
        amni_thumb_entry_t* e=&ctx->entries[i];
        if(e->in_use&&e->size==size&&amni_thumb_streq(e->path,path))return e;
    }
    return 0;
}
static int amni_thumb_find_free(amni_thumb_ctx_t* ctx){
    for(uint32_t i=0;i<AMNI_THUMB_MAX;i++)if(!ctx->entries[i].in_use)return (int)i;
    return -1;
}
static int amni_thumb_find_lru(amni_thumb_ctx_t* ctx){
    int idx=-1;uint64_t oldest=~0ull;
    for(uint32_t i=0;i<AMNI_THUMB_MAX;i++){
        if(ctx->entries[i].in_use&&ctx->entries[i].last_used_ms<=oldest){oldest=ctx->entries[i].last_used_ms;idx=(int)i;}
    }
    return idx;
}
uint32_t amni_thumb_get_or_make(amni_thumb_ctx_t* ctx, const char* path, uint32_t size, uint32_t bytes){
    if(!ctx||!path||!path[0]||size==0u)return 0u;
    amni_thumb_entry_t* hit=amni_thumb_find(ctx,path,size);
    if(hit){hit->last_used_ms=ctx->now_ms;ctx->hits++;return hit->id;}
    int slot=amni_thumb_find_free(ctx);
    if(slot<0){slot=amni_thumb_find_lru(ctx);if(slot<0)return 0u;ctx->evictions++;}
    amni_thumb_entry_t* e=&ctx->entries[slot];
    memset(e,0,sizeof(*e));
    e->in_use=1u;
    e->id=ctx->next_id++;
    amni_thumb_strcpy(e->path,path,AMNI_THUMB_PATH_MAX);
    e->size=size;
    e->bytes=bytes;
    e->last_used_ms=ctx->now_ms;
    ctx->generates++;
    return e->id;
}
uint32_t amni_thumb_count(const amni_thumb_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_THUMB_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
void amni_thumb_clear(amni_thumb_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx->entries,0,sizeof(ctx->entries));
}
