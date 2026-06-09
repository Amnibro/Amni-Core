#include "amni_core/otel_collector.h"
void amni_otel_init(amni_otel_t* o){ o->n_spans=0u; o->flushes=0u; o->exported=0u; o->rejected_batch_full=0u; }
uint32_t amni_otel_record(amni_otel_t* o, uint32_t span_id){
  if(o->n_spans>=AMNI_OTEL_BATCH_SIZE){ ++o->rejected_batch_full; return 0u; }
  o->spans[o->n_spans++]=span_id; return 1u;
}
uint32_t amni_otel_flush(amni_otel_t* o){
  if(o->n_spans==0u) return 0u;
  o->exported+=o->n_spans; o->n_spans=0u; ++o->flushes; return 1u;
}
