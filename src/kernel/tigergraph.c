#include "amni_core/tigergraph.h"
void amni_tgr_init(amni_tgr_t* t){ t->n=0u; t->accumulated=0u; t->rejected_cardinality_cap=0u; }
uint32_t amni_tgr_create(amni_tgr_t* t, uint32_t acc_id, uint32_t cap){
  if(t->n>=AMNI_TGR_MAX) return 0u;
  t->a[t->n].acc_id=acc_id; t->a[t->n].cap=cap; t->a[t->n].size=0u; ++t->n; return 1u;
}
uint32_t amni_tgr_accumulate(amni_tgr_t* t, uint32_t acc_id){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->a[i].acc_id==acc_id){
      if(t->a[i].size>=t->a[i].cap){ ++t->rejected_cardinality_cap; return 0u; }
      ++t->a[i].size; ++t->accumulated; return 1u;
    }
  }
  ++t->rejected_cardinality_cap; return 0u;
}
