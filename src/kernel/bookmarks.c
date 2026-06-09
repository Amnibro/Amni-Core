#include <string.h>
#include "amni_core/bookmarks.h"
static int amni_bm_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_bm_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_bm_init(amni_bm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_bm_entry_t* amni_bm_find(amni_bm_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_BM_MAX;i++)if(ctx->entries[i].in_use&&ctx->entries[i].id==id)return &ctx->entries[i];
    return 0;
}
amni_bm_entry_t* amni_bm_find_path(amni_bm_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_BM_MAX;i++)if(ctx->entries[i].in_use&&amni_bm_streq(ctx->entries[i].path,path))return &ctx->entries[i];
    return 0;
}
amni_bm_entry_t* amni_bm_find_label(amni_bm_ctx_t* ctx, const char* label){
    if(!ctx||!label)return 0;
    for(uint32_t i=0;i<AMNI_BM_MAX;i++)if(ctx->entries[i].in_use&&amni_bm_streq(ctx->entries[i].label,label))return &ctx->entries[i];
    return 0;
}
uint32_t amni_bm_add(amni_bm_ctx_t* ctx, const char* label, const char* path){
    if(!ctx||!label||!label[0]||!path||!path[0])return 0u;
    if(amni_bm_find_path(ctx,path)){ctx->rejected_dup_path++;return 0u;}
    if(amni_bm_find_label(ctx,label)){ctx->rejected_dup_label++;return 0u;}
    for(uint32_t i=0;i<AMNI_BM_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_bm_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_bm_strcpy(e->label,label,AMNI_BM_LABEL_MAX);
            amni_bm_strcpy(e->path,path,AMNI_BM_PATH_MAX);
            ctx->adds++;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_bm_rename(amni_bm_ctx_t* ctx, uint32_t id, const char* new_label){
    amni_bm_entry_t* e=amni_bm_find(ctx,id);
    if(!e||!new_label||!new_label[0])return 0;
    amni_bm_entry_t* c=amni_bm_find_label(ctx,new_label);
    if(c&&c!=e){ctx->rejected_dup_label++;return 0;}
    amni_bm_strcpy(e->label,new_label,AMNI_BM_LABEL_MAX);
    ctx->renames++;
    return 1;
}
int amni_bm_remove(amni_bm_ctx_t* ctx, uint32_t id){
    amni_bm_entry_t* e=amni_bm_find(ctx,id);
    if(!e)return 0;
    memset(e,0,sizeof(*e));
    ctx->removes++;
    return 1;
}
uint32_t amni_bm_count(const amni_bm_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_BM_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
