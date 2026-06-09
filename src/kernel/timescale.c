#include "amni_core/timescale.h"
void amni_tsc_init(amni_tsc_t* t){ t->n=0u; t->matched=0u; t->rejected_chunk_out_of_range=0u; }
uint32_t amni_tsc_add(amni_tsc_t* t, uint32_t chunk_id, uint32_t t_start, uint32_t t_end){
  if(t->n>=AMNI_TSC_MAX || t_end<t_start) return 0u;
  t->c[t->n].chunk_id=chunk_id; t->c[t->n].t_start=t_start; t->c[t->n].t_end=t_end; ++t->n; return 1u;
}
uint32_t amni_tsc_lookup(amni_tsc_t* t, uint32_t chunk_id, uint32_t ts){
  for(uint32_t k=0u;k<t->n;++k){
    if(t->c[k].chunk_id==chunk_id){
      return (ts>=t->c[k].t_start && ts<=t->c[k].t_end) ? (++t->matched, 1u) : (++t->rejected_chunk_out_of_range, 0u);
    }
  }
  ++t->rejected_chunk_out_of_range; return 0u;
}
