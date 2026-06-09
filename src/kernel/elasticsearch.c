#include <string.h>
#include "amni_core/elasticsearch.h"
static void amni_es_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_es_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_es_init(amni_es_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_doc=1u;}}
static int amni_es_find_index(const amni_es_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_ES_INDEX_MAX;i++)if(ctx->indexes[i].in_use&&amni_es_eq(ctx->indexes[i].name,name))return (int)i;
    return -1;
}
int amni_es_index(amni_es_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_es_find_index(ctx,name)>=0){ctx->rejected_dup_index++;return 0;}
    for(uint32_t i=0;i<AMNI_ES_INDEX_MAX;i++){
        if(!ctx->indexes[i].in_use){
            ctx->indexes[i].in_use=1u;ctx->indexes[i].docs=0u;
            amni_es_cpy(ctx->indexes[i].name,name,AMNI_ES_NAME_MAX);
            ctx->index_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_es_add(amni_es_ctx_t* ctx, const char* index, const char* term){
    if(!ctx||!index||!term)return 0u;
    if(!term[0]){ctx->rejected_empty_term++;return 0u;}
    int ii=amni_es_find_index(ctx,index);
    if(ii<0){ctx->rejected_no_index++;return 0u;}
    for(uint32_t i=0;i<AMNI_ES_DOC_MAX;i++){
        if(!ctx->docs[i].in_use){
            amni_es_doc_t* d=&ctx->docs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->index_idx=(uint32_t)ii;d->id=ctx->next_doc++;
            amni_es_cpy(d->term,term,AMNI_ES_TERM_MAX);
            ctx->indexes[ii].docs++;ctx->indexes_op++;
            return d->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
uint32_t amni_es_search(amni_es_ctx_t* ctx, const char* index, const char* term){
    if(!ctx||!index||!term)return 0u;
    int ii=amni_es_find_index(ctx,index);
    if(ii<0){ctx->rejected_no_index++;return 0u;}
    ctx->searches++;
    uint32_t hits=0u;
    for(uint32_t i=0;i<AMNI_ES_DOC_MAX;i++){
        amni_es_doc_t* d=&ctx->docs[i];
        if(d->in_use&&d->index_idx==(uint32_t)ii&&amni_es_eq(d->term,term))hits++;
    }
    ctx->hits+=hits;
    return hits;
}
