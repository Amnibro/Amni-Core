#include "amni_core/memcached.h"
void amni_mc_init(amni_mc_t* m){ m->n_slabs=0u; m->stored=0u; m->rejected_slab_oversize=0u; }
uint32_t amni_mc_register_slab(amni_mc_t* m, uint32_t class_id, uint32_t max_size){
  if(m->n_slabs>=AMNI_MC_MAX_CLASSES) return 0u;
  m->slabs[m->n_slabs].class_id=class_id; m->slabs[m->n_slabs].max_size=max_size; ++m->n_slabs; return 1u;
}
uint32_t amni_mc_store(amni_mc_t* m, uint32_t class_id, uint32_t item_size){
  for(uint32_t i=0u;i<m->n_slabs;++i) if(m->slabs[i].class_id==class_id){
    if(item_size>m->slabs[i].max_size){ ++m->rejected_slab_oversize; return 0u; }
    ++m->stored; return 1u;
  }
  ++m->rejected_slab_oversize; return 0u;
}
