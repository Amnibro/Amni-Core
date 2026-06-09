#ifndef AMNI_CORE_LLAMAINDEX_H
#define AMNI_CORE_LLAMAINDEX_H
#include <stdint.h>
#define AMNI_LLI_MAX_INDEXES 8u
#define AMNI_LLI_MAX_DOCS 32u
typedef struct { uint32_t id; uint32_t n_docs; } amni_lli_index_t;
typedef struct { amni_lli_index_t indexes[AMNI_LLI_MAX_INDEXES]; uint32_t n_indexes; uint32_t queries; uint32_t rejected_no_index; } amni_lli_t;
void amni_lli_init(amni_lli_t*);
uint32_t amni_lli_create_index(amni_lli_t*, uint32_t);
uint32_t amni_lli_add_doc(amni_lli_t*, uint32_t);
uint32_t amni_lli_query(amni_lli_t*, uint32_t);
#endif
