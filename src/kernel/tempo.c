#include "amni_core/tempo.h"
void amni_tempo_init(amni_tempo_t* t, uint32_t window){ t->n_traces=0u; t->now=0u; t->window=window; t->fetched=0u; t->rejected_outside_window=0u; }
uint32_t amni_tempo_advance(amni_tempo_t* t, uint32_t dt){ t->now+=dt; return 1u; }
uint32_t amni_tempo_store(amni_tempo_t* t, uint32_t trace_id){
  if(t->n_traces>=AMNI_TEMPO_MAX_TRACES) return 0u;
  amni_tempo_trace_t* tr=&t->traces[t->n_traces++]; tr->trace_id=trace_id; tr->timestamp=t->now; return 1u;
}
uint32_t amni_tempo_fetch(amni_tempo_t* t, uint32_t trace_id){
  for(uint32_t i=0u;i<t->n_traces;++i) if(t->traces[i].trace_id==trace_id){
    if(t->now - t->traces[i].timestamp > t->window){ ++t->rejected_outside_window; return 0u; }
    ++t->fetched; return 1u;
  }
  return 0u;
}
