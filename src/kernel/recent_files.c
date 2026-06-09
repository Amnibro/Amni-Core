#include <string.h>
#include "amni_core/recent_files.h"
static int amni_recent_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_recent_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_recent_init(amni_recent_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
void amni_recent_advance(amni_recent_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
int amni_recent_push(amni_recent_ctx_t* ctx, const char* path){
    if(!ctx||!path||!path[0])return 0;
    int found=-1;
    for(uint32_t i=0;i<ctx->count;i++)if(ctx->entries[i].in_use&&amni_recent_streq(ctx->entries[i].path,path)){found=(int)i;break;}
    if(found>=0){
        amni_recent_entry_t tmp=ctx->entries[found];
        for(int j=found;j>0;j--)ctx->entries[j]=ctx->entries[j-1];
        tmp.accessed_ms=ctx->now_ms;
        ctx->entries[0]=tmp;
        ctx->bumps++;
        return 1;
    }
    if(ctx->count>=AMNI_RECENT_MAX){ctx->evictions++;ctx->count=AMNI_RECENT_MAX-1u;}
    for(int j=(int)ctx->count;j>0;j--)ctx->entries[j]=ctx->entries[j-1];
    memset(&ctx->entries[0],0,sizeof(ctx->entries[0]));
    ctx->entries[0].in_use=1u;
    amni_recent_strcpy(ctx->entries[0].path,path,AMNI_RECENT_PATH_MAX);
    ctx->entries[0].accessed_ms=ctx->now_ms;
    ctx->count++;
    ctx->pushes++;
    return 1;
}
int amni_recent_remove(amni_recent_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<ctx->count;i++){
        if(ctx->entries[i].in_use&&amni_recent_streq(ctx->entries[i].path,path)){
            for(uint32_t j=i;j<ctx->count-1u;j++)ctx->entries[j]=ctx->entries[j+1];
            memset(&ctx->entries[ctx->count-1u],0,sizeof(ctx->entries[0]));
            ctx->count--;
            return 1;
        }
    }
    return 0;
}
const amni_recent_entry_t* amni_recent_at(const amni_recent_ctx_t* ctx, uint32_t pos){
    if(!ctx||pos>=ctx->count)return 0;
    return &ctx->entries[pos];
}
uint32_t amni_recent_count(const amni_recent_ctx_t* ctx){
    return ctx?ctx->count:0u;
}
void amni_recent_clear(amni_recent_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx->entries,0,sizeof(ctx->entries));
    ctx->count=0u;
}
