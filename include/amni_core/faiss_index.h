#ifndef AMNI_CORE_FAISS_INDEX_H
#define AMNI_CORE_FAISS_INDEX_H
#include <stdint.h>
#define AMNI_FAISS_MAX_VECS 64u
typedef struct { uint32_t id; uint32_t centroid; } amni_faiss_vec_t;
typedef struct { amni_faiss_vec_t vecs[AMNI_FAISS_MAX_VECS]; uint32_t n_vecs; uint32_t trained; uint32_t adds; uint32_t searches; uint32_t rejected_index_untrained; } amni_faiss_t;
void amni_faiss_init(amni_faiss_t*);
uint32_t amni_faiss_train(amni_faiss_t*);
uint32_t amni_faiss_add(amni_faiss_t*, uint32_t, uint32_t);
uint32_t amni_faiss_search(amni_faiss_t*, uint32_t);
#endif
