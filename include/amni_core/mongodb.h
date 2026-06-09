#ifndef AMNI_CORE_MONGODB_H
#define AMNI_CORE_MONGODB_H
#include <stdint.h>
#define AMNI_MONGO_COLL_MAX 4
#define AMNI_MONGO_DOC_MAX 32
#define AMNI_MONGO_NAME_MAX 24
typedef struct{
    uint32_t in_use;
    char name[AMNI_MONGO_NAME_MAX];
    uint64_t docs;
}amni_mongo_coll_t;
typedef struct{
    uint32_t in_use;
    uint32_t coll_idx;
    uint32_t id;
    uint64_t size_bytes;
}amni_mongo_doc_t;
typedef struct{
    amni_mongo_coll_t colls[AMNI_MONGO_COLL_MAX];
    amni_mongo_doc_t docs[AMNI_MONGO_DOC_MAX];
    uint32_t next_doc;
    uint64_t coll_adds;
    uint64_t inserts;
    uint64_t finds;
    uint64_t deletes;
    uint64_t rejected_dup_coll;
    uint64_t rejected_no_coll;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_mongo_ctx_t;
void amni_mongo_init(amni_mongo_ctx_t* ctx);
int amni_mongo_coll(amni_mongo_ctx_t* ctx, const char* name);
uint32_t amni_mongo_insert(amni_mongo_ctx_t* ctx, const char* coll, uint64_t size_bytes);
int amni_mongo_find(amni_mongo_ctx_t* ctx, const char* coll, uint32_t doc_id);
int amni_mongo_delete(amni_mongo_ctx_t* ctx, const char* coll, uint32_t doc_id);
#endif
