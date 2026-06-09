#include <string.h>
#include <stdio.h>
#include "amni_core/trash.h"
static int amni_trash_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_trash_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_trash_init(amni_trash_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
void amni_trash_advance(amni_trash_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
}
amni_trash_entry_t* amni_trash_find(amni_trash_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_TRASH_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].id==id)return &ctx->entries[i];
    return 0;
}
uint32_t amni_trash_send(amni_trash_ctx_t* ctx, const char* original_path, uint64_t size){
    if(!ctx||!original_path||!original_path[0])return 0u;
    for(uint32_t i=0;i<AMNI_TRASH_MAX;i++){
        if(ctx->entries[i].in_use&&amni_trash_streq(ctx->entries[i].original_path,original_path)){
            ctx->rejected_collision++;return 0u;
        }
    }
    for(uint32_t i=0;i<AMNI_TRASH_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_trash_entry_t* t=&ctx->entries[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;
            t->id=ctx->next_id++;
            amni_trash_strcpy(t->original_path,original_path,AMNI_TRASH_PATH_MAX);
            snprintf(t->trash_path,AMNI_TRASH_PATH_MAX,"~/.local/share/Trash/files/%u",t->id);
            t->deleted_ms=ctx->now_ms;
            t->size=size;
            ctx->bytes_held+=size;
            ctx->trashes++;
            return t->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_trash_restore(amni_trash_ctx_t* ctx, uint32_t id, int parent_exists){
    amni_trash_entry_t* t=amni_trash_find(ctx,id);
    if(!t)return 0;
    if(!parent_exists){ctx->rejected_orphan++;return 0;}
    if(ctx->bytes_held>=t->size)ctx->bytes_held-=t->size;else ctx->bytes_held=0ull;
    memset(t,0,sizeof(*t));
    ctx->restores++;
    return 1;
}
int amni_trash_purge(amni_trash_ctx_t* ctx, uint32_t id){
    amni_trash_entry_t* t=amni_trash_find(ctx,id);
    if(!t)return 0;
    if(ctx->bytes_held>=t->size)ctx->bytes_held-=t->size;else ctx->bytes_held=0ull;
    memset(t,0,sizeof(*t));
    ctx->purges++;
    return 1;
}
uint32_t amni_trash_empty(amni_trash_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TRASH_MAX;i++){
        if(ctx->entries[i].in_use){
            memset(&ctx->entries[i],0,sizeof(ctx->entries[i]));
            n++;
        }
    }
    ctx->bytes_held=0ull;
    ctx->purges+=n;
    return n;
}
uint32_t amni_trash_count(const amni_trash_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TRASH_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
