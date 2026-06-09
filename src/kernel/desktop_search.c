#include <string.h>
#include "amni_core/desktop_search.h"
static char amni_dsearch_lower(char c){
    return (c>='A'&&c<='Z')?(char)(c+32):c;
}
static int amni_dsearch_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static int amni_dsearch_substr_ci(const char* hay, const char* needle){
    if(!needle[0])return 1;
    for(uint32_t i=0;hay[i];i++){
        uint32_t j=0;
        while(hay[i+j]&&needle[j]&&amni_dsearch_lower(hay[i+j])==amni_dsearch_lower(needle[j]))j++;
        if(!needle[j])return 1;
    }
    return 0;
}
static void amni_dsearch_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_dsearch_init(amni_dsearch_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_dsearch_index(amni_dsearch_ctx_t* ctx, const char* path, uint64_t size){
    if(!ctx||!path||!path[0])return 0u;
    for(uint32_t i=0;i<AMNI_DSEARCH_INDEX_MAX;i++)if(ctx->entries[i].in_use&&amni_dsearch_streq(ctx->entries[i].path,path)){ctx->rejected_dup++;return 0u;}
    for(uint32_t i=0;i<AMNI_DSEARCH_INDEX_MAX;i++){
        if(!ctx->entries[i].in_use){
            amni_dsearch_entry_t* e=&ctx->entries[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;
            e->id=ctx->next_id++;
            amni_dsearch_strcpy(e->path,path,AMNI_DSEARCH_PATH_MAX);
            e->size=size;
            ctx->indexes++;
            return e->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_dsearch_remove_path(amni_dsearch_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_DSEARCH_INDEX_MAX;i++){
        if(ctx->entries[i].in_use&&amni_dsearch_streq(ctx->entries[i].path,path)){
            memset(&ctx->entries[i],0,sizeof(ctx->entries[i]));
            ctx->removes++;
            return 1;
        }
    }
    return 0;
}
uint32_t amni_dsearch_query(amni_dsearch_ctx_t* ctx, const char* needle, uint32_t* out_ids, uint32_t out_max){
    if(!ctx||!needle||!out_ids||out_max==0u)return 0u;
    ctx->queries++;
    uint32_t cap=out_max>AMNI_DSEARCH_RESULTS_MAX?AMNI_DSEARCH_RESULTS_MAX:out_max;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DSEARCH_INDEX_MAX&&n<cap;i++){
        if(ctx->entries[i].in_use&&amni_dsearch_substr_ci(ctx->entries[i].path,needle)){
            out_ids[n++]=ctx->entries[i].id;
        }
    }
    return n;
}
uint32_t amni_dsearch_count(const amni_dsearch_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DSEARCH_INDEX_MAX;i++)if(ctx->entries[i].in_use)n++;
    return n;
}
