#include "amni_core/typesense.h"
void amni_ts_init(amni_ts_t* t){ t->n_facets=0u; t->indexed=0u; t->rejected_facet_overflow=0u; }
uint32_t amni_ts_register(amni_ts_t* t, uint32_t facet_id, uint32_t cap){
  if(t->n_facets>=AMNI_TS_MAX_FACETS) return 0u;
  t->facets[t->n_facets].facet_id=facet_id; t->facets[t->n_facets].values_seen=0u; t->facets[t->n_facets].cap=cap; ++t->n_facets; return 1u;
}
uint32_t amni_ts_facet(amni_ts_t* t, uint32_t facet_id){
  for(uint32_t i=0u;i<t->n_facets;++i) if(t->facets[i].facet_id==facet_id){
    if(t->facets[i].values_seen>=t->facets[i].cap){ ++t->rejected_facet_overflow; return 0u; }
    ++t->facets[i].values_seen; ++t->indexed; return 1u;
  }
  ++t->rejected_facet_overflow; return 0u;
}
