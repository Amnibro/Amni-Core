#include "amni_core/annoy.h"
void amni_an_init(amni_an_t* a){ a->n=0u; a->added=0u; a->rejected_tree_cap=0u; }
uint32_t amni_an_create(amni_an_t* a, uint32_t forest_id, uint32_t tree_cap){
  if(a->n>=AMNI_AN_MAX) return 0u;
  a->f[a->n].forest_id=forest_id; a->f[a->n].tree_cap=tree_cap; a->f[a->n].trees=0u; ++a->n; return 1u;
}
uint32_t amni_an_add_tree(amni_an_t* a, uint32_t forest_id){
  for(uint32_t i=0u;i<a->n;++i){
    if(a->f[i].forest_id==forest_id){
      if(a->f[i].trees>=a->f[i].tree_cap){ ++a->rejected_tree_cap; return 0u; }
      ++a->f[i].trees; ++a->added; return 1u;
    }
  }
  ++a->rejected_tree_cap; return 0u;
}
