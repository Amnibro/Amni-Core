#include "amni_core/marker.h"
void amni_mrk_init(amni_mrk_t* m){ m->n=0u; m->converted=0u; m->rejected_doc_hash=0u; }
uint32_t amni_mrk_register(amni_mrk_t* m, uint32_t doc_id, uint32_t expected_hash){
  if(m->n>=AMNI_MRK_MAX) return 0u;
  m->d[m->n].doc_id=doc_id; m->d[m->n].expected_hash=expected_hash; ++m->n; return 1u;
}
uint32_t amni_mrk_convert(amni_mrk_t* m, uint32_t doc_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<m->n;++i){
    if(m->d[i].doc_id==doc_id){
      return (m->d[i].expected_hash==observed_hash) ? (++m->converted, 1u) : (++m->rejected_doc_hash, 0u);
    }
  }
  ++m->rejected_doc_hash; return 0u;
}
