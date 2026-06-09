#include "amni_core/jaeger_query.h"
void amni_jq_init(amni_jq_t* j){ j->n_traces=0u; j->lookups=0u; j->rejected_trace_not_found=0u; }
uint32_t amni_jq_ingest(amni_jq_t* j, uint32_t trace_id, uint32_t n_spans){
  if(j->n_traces>=AMNI_JQ_MAX_TRACES) return 0u;
  amni_jq_trace_t* t=&j->traces[j->n_traces++]; t->trace_id=trace_id; t->n_spans=n_spans; return 1u;
}
uint32_t amni_jq_lookup(amni_jq_t* j, uint32_t trace_id){
  for(uint32_t i=0u;i<j->n_traces;++i) if(j->traces[i].trace_id==trace_id){ ++j->lookups; return j->traces[i].n_spans; }
  ++j->rejected_trace_not_found; return 0u;
}
