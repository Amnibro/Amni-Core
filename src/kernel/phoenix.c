#include "amni_core/phoenix.h"
void amni_phx_init(amni_phx_t* p){ p->recorded=0u; p->rejected_span_kind_invalid=0u; }
uint32_t amni_phx_record(amni_phx_t* p, uint32_t span_kind){
  return (span_kind>=AMNI_PHX_KIND_INTERNAL && span_kind<=AMNI_PHX_KIND_CONSUMER) ? (++p->recorded, 1u) : (++p->rejected_span_kind_invalid, 0u);
}
