#include <string.h>
#include "amni_core/mongodb.h"
static void amni_mongo_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_mongo_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_mongo_init(amni_mongo_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_doc=1u;}}
static int amni_mongo_find_coll(const amni_mongo_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_MONGO_COLL_MAX;i++)if(ctx->colls[i].in_use&&amni_mongo_eq(ctx->colls[i].name,name))return (int)i;
    return -1;
}
int amni_mongo_coll(amni_mongo_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_mongo_find_coll(ctx,name)>=0){ctx->rejected_dup_coll++;return 0;}
    for(uint32_t i=0;i<AMNI_MONGO_COLL_MAX;i++){
        if(!ctx->colls[i].in_use){
            ctx->colls[i].in_use=1u;ctx->colls[i].docs=0u;
            amni_mongo_cpy(ctx->colls[i].name,name,AMNI_MONGO_NAME_MAX);
            ctx->coll_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_mongo_insert(amni_mongo_ctx_t* ctx, const char* coll, uint64_t size_bytes){
    if(!ctx||!coll)return 0u;
    int ci=amni_mongo_find_coll(ctx,coll);
    if(ci<0){ctx->rejected_no_coll++;return 0u;}
    for(uint32_t i=0;i<AMNI_MONGO_DOC_MAX;i++){
        if(!ctx->docs[i].in_use){
            amni_mongo_doc_t* d=&ctx->docs[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;d->coll_idx=(uint32_t)ci;d->id=ctx->next_doc++;d->size_bytes=size_bytes;
            ctx->colls[ci].docs++;ctx->inserts++;
            return d->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_mongo_doc_t* amni_mongo_find_doc(amni_mongo_ctx_t* ctx, uint32_t coll_idx, uint32_t id){
    for(uint32_t i=0;i<AMNI_MONGO_DOC_MAX;i++)if(ctx->docs[i].in_use&&ctx->docs[i].coll_idx==coll_idx&&ctx->docs[i].id==id)return &ctx->docs[i];
    return 0;
}
int amni_mongo_find(amni_mongo_ctx_t* ctx, const char* coll, uint32_t doc_id){
    if(!ctx||!coll)return 0;
    int ci=amni_mongo_find_coll(ctx,coll);
    if(ci<0){ctx->rejected_no_coll++;return 0;}
    amni_mongo_doc_t* d=amni_mongo_find_doc(ctx,(uint32_t)ci,doc_id);
    if(!d){ctx->rejected_unknown++;return 0;}
    ctx->finds++;return 1;
}
int amni_mongo_delete(amni_mongo_ctx_t* ctx, const char* coll, uint32_t doc_id){
    if(!ctx||!coll)return 0;
    int ci=amni_mongo_find_coll(ctx,coll);
    if(ci<0){ctx->rejected_no_coll++;return 0;}
    amni_mongo_doc_t* d=amni_mongo_find_doc(ctx,(uint32_t)ci,doc_id);
    if(!d){ctx->rejected_unknown++;return 0;}
    d->in_use=0u;ctx->colls[ci].docs--;ctx->deletes++;return 1;
}
