#include <string.h>
#include "amni_core/file_manager.h"
static int amni_fm_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_fm_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_fm_init(amni_fm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_fm_entry_t* amni_fm_find(amni_fm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_FM_ENTRIES_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].id==id)return &ctx->entries[i];
    return 0;
}
amni_fm_entry_t* amni_fm_find_path(amni_fm_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_FM_ENTRIES_MAX;i++)if(ctx->entries[i].in_use&&amni_fm_streq(ctx->entries[i].path,path))return &ctx->entries[i];
    return 0;
}
uint32_t amni_fm_create(amni_fm_ctx_t* ctx, const char* path, uint32_t type, uint64_t size){
    if(!ctx||!path||!path[0])return 0u;
    if(type>AMNI_FM_TYPE_DIR)return 0u;
    if(amni_fm_find_path(ctx,path)){ctx->rejected_dup_path++;return 0u;}
    for(uint32_t i=0;i<AMNI_FM_ENTRIES_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_fm_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            e->type=type;
            e->size=type==AMNI_FM_TYPE_DIR?0ull:size;
            amni_fm_strcpy(e->path,path,AMNI_FM_PATH_MAX);
            ctx->total_bytes+=e->size;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_fm_rename(amni_fm_ctx_t* ctx, uint32_t id, const char* new_path){
    amni_fm_entry_t* e=amni_fm_find(ctx,id);
    if(!e||!new_path||!new_path[0]){if(ctx&&!e)ctx->rejected_not_found++;return 0;}
    if(amni_fm_streq(e->path,new_path)){ctx->rejected_same_path++;return 0;}
    if(amni_fm_find_path(ctx,new_path)){ctx->rejected_dup_path++;return 0;}
    amni_fm_strcpy(e->path,new_path,AMNI_FM_PATH_MAX);
    ctx->renames++;
    return 1;
}
int amni_fm_copy(amni_fm_ctx_t* ctx, uint32_t id, const char* dest_path){
    amni_fm_entry_t* e=amni_fm_find(ctx,id);
    if(!e||!dest_path||!dest_path[0]){if(ctx&&!e)ctx->rejected_not_found++;return 0;}
    if(amni_fm_streq(e->path,dest_path)){ctx->rejected_same_path++;return 0;}
    if(amni_fm_find_path(ctx,dest_path)){ctx->rejected_dup_path++;return 0;}
    uint32_t new_id=amni_fm_create(ctx,dest_path,e->type,e->size);
    if(new_id==0u)return 0;
    ctx->copies++;
    return 1;
}
int amni_fm_move(amni_fm_ctx_t* ctx, uint32_t id, const char* dest_path){
    amni_fm_entry_t* e=amni_fm_find(ctx,id);
    if(!e||!dest_path||!dest_path[0]){if(ctx&&!e)ctx->rejected_not_found++;return 0;}
    if(amni_fm_streq(e->path,dest_path)){ctx->rejected_same_path++;return 0;}
    if(amni_fm_find_path(ctx,dest_path)){ctx->rejected_dup_path++;return 0;}
    amni_fm_strcpy(e->path,dest_path,AMNI_FM_PATH_MAX);
    ctx->moves++;
    return 1;
}
int amni_fm_delete(amni_fm_ctx_t* ctx, uint32_t id){
    amni_fm_entry_t* e=amni_fm_find(ctx,id);
    if(!e){if(ctx)ctx->rejected_not_found++;return 0;}
    if(ctx->total_bytes>=e->size)ctx->total_bytes-=e->size;else ctx->total_bytes=0ull;
    memset(e,0,sizeof(*e));
    ctx->deletes++;
    return 1;
}
uint32_t amni_fm_count(const amni_fm_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FM_ENTRIES_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
