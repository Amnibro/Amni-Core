#ifndef AMNI_CORE_QDRANT_H
#define AMNI_CORE_QDRANT_H
#include <stdint.h>
#define AMNI_QDR_MAX_COLLS 8u
#define AMNI_QDR_MAX_VECS 32u
#define AMNI_QDR_DIM 8u
typedef struct { uint32_t id; float vec[AMNI_QDR_DIM]; } amni_qdr_pt_t;
typedef struct { char name[32]; uint32_t embed_dim; amni_qdr_pt_t pts[AMNI_QDR_MAX_VECS]; uint32_t n_pts; } amni_qdr_coll_t;
typedef struct { amni_qdr_coll_t colls[AMNI_QDR_MAX_COLLS]; uint32_t n_colls; uint32_t inserts; uint32_t rejected_dim_mismatch; } amni_qdr_t;
void amni_qdr_init(amni_qdr_t*);
uint32_t amni_qdr_create(amni_qdr_t*, const char*, uint32_t);
uint32_t amni_qdr_insert(amni_qdr_t*, uint32_t, uint32_t, const float*, uint32_t);
#endif
