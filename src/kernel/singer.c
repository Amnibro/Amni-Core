#include "amni_core/singer.h"
void amni_sng_init(amni_sng_t* s){ s->last_kind=0u; s->records=0u; s->states=0u; s->rejected_kind_out_of_order=0u; }
uint32_t amni_sng_emit(amni_sng_t* s, uint32_t kind){
  if(kind!=AMNI_SNG_REC && kind!=AMNI_SNG_STATE){ ++s->rejected_kind_out_of_order; return 0u; }
  if(kind==AMNI_SNG_STATE && s->last_kind!=AMNI_SNG_REC){ ++s->rejected_kind_out_of_order; return 0u; }
  s->last_kind=kind;
  return (kind==AMNI_SNG_REC) ? (++s->records, 1u) : (++s->states, 1u);
}
