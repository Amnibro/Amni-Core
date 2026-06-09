#ifndef AMNI_CORE_MILVUS_H
#define AMNI_CORE_MILVUS_H
#include <stdint.h>
#define AMNI_MLV_MAX_COLLS 8u
#define AMNI_MLV_MAX_VECS 32u
typedef struct { char name[32]; uint32_t n_vecs; } amni_mlv_coll_t;
typedef struct { amni_mlv_coll_t colls[AMNI_MLV_MAX_COLLS]; uint32_t n_colls; uint32_t inserts; uint32_t rejected_no_collection; } amni_mlv_t;
void amni_mlv_init(amni_mlv_t*);
uint32_t amni_mlv_create_collection(amni_mlv_t*, const char*);
uint32_t amni_mlv_drop_collection(amni_mlv_t*, uint32_t);
uint32_t amni_mlv_insert(amni_mlv_t*, uint32_t);
#endif
