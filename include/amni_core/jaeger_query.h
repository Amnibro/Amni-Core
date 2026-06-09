#ifndef AMNI_CORE_JAEGER_QUERY_H
#define AMNI_CORE_JAEGER_QUERY_H
#include <stdint.h>
#define AMNI_JQ_MAX_TRACES 32u
typedef struct { uint32_t trace_id; uint32_t n_spans; } amni_jq_trace_t;
typedef struct { amni_jq_trace_t traces[AMNI_JQ_MAX_TRACES]; uint32_t n_traces; uint32_t lookups; uint32_t rejected_trace_not_found; } amni_jq_t;
void amni_jq_init(amni_jq_t*);
uint32_t amni_jq_ingest(amni_jq_t*, uint32_t, uint32_t);
uint32_t amni_jq_lookup(amni_jq_t*, uint32_t);
#endif
