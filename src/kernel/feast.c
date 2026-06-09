#include "amni_core/feast.h"
void amni_fst_init(amni_fst_t* f){ f->n=0u; f->served=0u; f->rejected_store_divergence=0u; }
uint32_t amni_fst_register(amni_fst_t* f, uint32_t feat_id){
  if(f->n>=AMNI_FST_MAX) return 0u;
  f->f[f->n].feat_id=feat_id; f->f[f->n].online_ver=0u; f->f[f->n].offline_ver=0u; ++f->n; return 1u;
}
uint32_t amni_fst_materialize(amni_fst_t* f, uint32_t feat_id, uint32_t online_ver, uint32_t offline_ver){
  for(uint32_t i=0u;i<f->n;++i){
    if(f->f[i].feat_id==feat_id){ f->f[i].online_ver=online_ver; f->f[i].offline_ver=offline_ver; return 1u; }
  }
  return 0u;
}
uint32_t amni_fst_serve(amni_fst_t* f, uint32_t feat_id){
  for(uint32_t i=0u;i<f->n;++i){
    if(f->f[i].feat_id==feat_id){
      return (f->f[i].online_ver==f->f[i].offline_ver && f->f[i].online_ver!=0u) ? (++f->served, 1u) : (++f->rejected_store_divergence, 0u);
    }
  }
  ++f->rejected_store_divergence; return 0u;
}
