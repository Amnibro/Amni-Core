#include "amni_core/hopsworks.h"
void amni_hw_init(amni_hw_t* h){ h->n=0u; h->predicted=0u; h->rejected_train_serve_skew=0u; }
uint32_t amni_hw_register(amni_hw_t* h, uint32_t feat_id, uint32_t train_hash){
  if(h->n>=AMNI_HW_MAX) return 0u;
  h->f[h->n].feat_id=feat_id; h->f[h->n].train_hash=train_hash; h->f[h->n].serve_hash=0u; ++h->n; return 1u;
}
uint32_t amni_hw_predict(amni_hw_t* h, uint32_t feat_id, uint32_t serve_hash){
  for(uint32_t i=0u;i<h->n;++i){
    if(h->f[i].feat_id==feat_id){
      h->f[i].serve_hash=serve_hash;
      return (h->f[i].train_hash==serve_hash) ? (++h->predicted, 1u) : (++h->rejected_train_serve_skew, 0u);
    }
  }
  ++h->rejected_train_serve_skew; return 0u;
}
