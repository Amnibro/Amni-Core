#include "amni_core/temporal.h"
void amni_temporal_init(amni_temporal_t* t){ t->n_events=0u; t->last_seq=0u; t->appended=0u; t->rejected_event_out_of_order=0u; }
uint32_t amni_temporal_append(amni_temporal_t* t, uint32_t seq, uint32_t event_type){
  if(t->n_events>=AMNI_TEMPORAL_MAX_EVENTS) return 0u;
  if(seq<=t->last_seq){ ++t->rejected_event_out_of_order; return 0u; }
  t->events[t->n_events].seq=seq; t->events[t->n_events].event_type=event_type; ++t->n_events; t->last_seq=seq; ++t->appended; return 1u;
}
