#ifndef AMNI_CORE_ELASTICSEARCH_H
#define AMNI_CORE_ELASTICSEARCH_H
#include <stdint.h>
#define AMNI_ES_INDEX_MAX 4
#define AMNI_ES_DOC_MAX 32
#define AMNI_ES_NAME_MAX 24
#define AMNI_ES_TERM_MAX 32
typedef struct{
    uint32_t in_use;
    char name[AMNI_ES_NAME_MAX];
    uint64_t docs;
}amni_es_index_t;
typedef struct{
    uint32_t in_use;
    uint32_t index_idx;
    uint32_t id;
    char term[AMNI_ES_TERM_MAX];
}amni_es_doc_t;
typedef struct{
    amni_es_index_t indexes[AMNI_ES_INDEX_MAX];
    amni_es_doc_t docs[AMNI_ES_DOC_MAX];
    uint32_t next_doc;
    uint64_t index_adds;
    uint64_t indexes_op;
    uint64_t searches;
    uint64_t hits;
    uint64_t rejected_dup_index;
    uint64_t rejected_no_index;
    uint64_t rejected_full;
    uint64_t rejected_empty_term;
}amni_es_ctx_t;
void amni_es_init(amni_es_ctx_t* ctx);
int amni_es_index(amni_es_ctx_t* ctx, const char* name);
uint32_t amni_es_add(amni_es_ctx_t* ctx, const char* index, const char* term);
uint32_t amni_es_search(amni_es_ctx_t* ctx, const char* index, const char* term);
#endif
