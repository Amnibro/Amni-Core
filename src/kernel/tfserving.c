#include "amni_core/tfserving.h"
void amni_tfs_init(amni_tfs_t* t){ t->n=0u; t->served=0u; t->rejected_signature_mismatch=0u; }
uint32_t amni_tfs_register(amni_tfs_t* t, uint32_t model_id, uint32_t signature_hash){
  if(t->n>=AMNI_TFS_MAX) return 0u;
  t->m[t->n].model_id=model_id; t->m[t->n].signature_hash=signature_hash; ++t->n; return 1u;
}
uint32_t amni_tfs_predict(amni_tfs_t* t, uint32_t model_id, uint32_t input_sig){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->m[i].model_id==model_id){
      return (t->m[i].signature_hash==input_sig) ? (++t->served, 1u) : (++t->rejected_signature_mismatch, 0u);
    }
  }
  ++t->rejected_signature_mismatch; return 0u;
}
