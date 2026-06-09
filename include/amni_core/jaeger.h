#ifndef AMNI_CORE_JAEGER_H
#define AMNI_CORE_JAEGER_H
#include <stdint.h>
#define AMNI_JAEGER_TRACE_MAX 8
#define AMNI_JAEGER_SPAN_MAX 32
#define AMNI_JAEGER_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char service[AMNI_JAEGER_NAME_MAX];
    uint32_t span_count;
}amni_jaeger_trace_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t trace_idx;
    uint32_t parent_span_id;
    uint64_t duration_us;
    char op[AMNI_JAEGER_NAME_MAX];
}amni_jaeger_span_t;
typedef struct{
    amni_jaeger_trace_t traces[AMNI_JAEGER_TRACE_MAX];
    amni_jaeger_span_t spans[AMNI_JAEGER_SPAN_MAX];
    uint32_t next_trace;
    uint32_t next_span;
    uint64_t trace_starts;
    uint64_t span_starts;
    uint64_t span_ends;
    uint64_t rejected_no_trace;
    uint64_t rejected_full;
    uint64_t rejected_unknown_span;
}amni_jaeger_ctx_t;
void amni_jaeger_init(amni_jaeger_ctx_t* ctx);
uint32_t amni_jaeger_start_trace(amni_jaeger_ctx_t* ctx, const char* service);
uint32_t amni_jaeger_start_span(amni_jaeger_ctx_t* ctx, uint32_t trace_id, uint32_t parent_span_id, const char* op);
int amni_jaeger_end_span(amni_jaeger_ctx_t* ctx, uint32_t span_id, uint64_t duration_us);
#endif
