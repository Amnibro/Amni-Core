#include "amni_core/dgraph.h"
void amni_dg_init(amni_dg_t* d){ d->n=0u; d->asserted=0u; d->rejected_predicate_type=0u; }
uint32_t amni_dg_schema(amni_dg_t* d, uint32_t pred_id, uint32_t type_tag){
  if(d->n>=AMNI_DG_MAX) return 0u;
  d->p[d->n].pred_id=pred_id; d->p[d->n].type_tag=type_tag; ++d->n; return 1u;
}
uint32_t amni_dg_assert(amni_dg_t* d, uint32_t pred_id, uint32_t type_tag){
  for(uint32_t i=0u;i<d->n;++i){
    if(d->p[i].pred_id==pred_id){
      return (d->p[i].type_tag==type_tag) ? (++d->asserted, 1u) : (++d->rejected_predicate_type, 0u);
    }
  }
  ++d->rejected_predicate_type; return 0u;
}
