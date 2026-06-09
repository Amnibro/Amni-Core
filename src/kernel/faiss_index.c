#include "amni_core/faiss_index.h"
void amni_faiss_init(amni_faiss_t* f){ f->n_vecs=0u; f->trained=0u; f->adds=0u; f->searches=0u; f->rejected_index_untrained=0u; }
uint32_t amni_faiss_train(amni_faiss_t* f){ f->trained=1u; return 1u; }
uint32_t amni_faiss_add(amni_faiss_t* f, uint32_t id, uint32_t centroid){
  if(!f->trained){ ++f->rejected_index_untrained; return 0u; }
  if(f->n_vecs>=AMNI_FAISS_MAX_VECS) return 0u;
  amni_faiss_vec_t* v=&f->vecs[f->n_vecs++]; v->id=id; v->centroid=centroid; ++f->adds; return 1u;
}
uint32_t amni_faiss_search(amni_faiss_t* f, uint32_t centroid){
  if(!f->trained){ ++f->rejected_index_untrained; return 0u; }
  uint32_t hits=0u;
  for(uint32_t i=0u;i<f->n_vecs;++i) if(f->vecs[i].centroid==centroid) ++hits;
  ++f->searches; return hits;
}
