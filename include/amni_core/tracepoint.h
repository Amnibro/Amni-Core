#ifndef AMNI_CORE_TRACEPOINT_H
#define AMNI_CORE_TRACEPOINT_H
#include <stdint.h>
#define AMNI_TRACE_MAX 64u
#define AMNI_TRACE_RING 1024u
#define AMNI_TRACE_NAME_MAX 32u
#define AMNI_TRACE_CAT_KERN  0x01u
#define AMNI_TRACE_CAT_IRQ   0x02u
#define AMNI_TRACE_CAT_GPU   0x04u
#define AMNI_TRACE_CAT_NET   0x08u
#define AMNI_TRACE_CAT_VFS   0x10u
#define AMNI_TRACE_CAT_SCHED 0x20u
#define AMNI_TRACE_CAT_USER  0x40u
#define AMNI_TRACE_CAT_ALL   0xFFu
typedef struct{
    uint64_t tsc;
    uint32_t tp_id;
    uint32_t cat;
    uint64_t a;
    uint64_t b;
    uint64_t c;
    uint32_t cpu;
    uint32_t seq;
}amni_trace_event_t;
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t cat;
    uint64_t hits;
    uint64_t drops;
    char name[AMNI_TRACE_NAME_MAX];
}amni_trace_point_t;
typedef struct{
    amni_trace_point_t points[AMNI_TRACE_MAX];
    uint32_t point_count;
    uint32_t next_id;
    amni_trace_event_t ring[AMNI_TRACE_RING];
    uint32_t head;
    uint32_t tail;
    uint32_t enabled;
    uint32_t cat_mask;
    uint64_t emitted;
    uint64_t dropped;
    uint32_t seq;
}amni_trace_ctx_t;
void amni_trace_init(amni_trace_ctx_t* ctx);
void amni_trace_enable(amni_trace_ctx_t* ctx, uint32_t cat_mask);
void amni_trace_disable(amni_trace_ctx_t* ctx);
uint32_t amni_trace_register(amni_trace_ctx_t* ctx, const char* name, uint32_t cat);
int amni_trace_emit(amni_trace_ctx_t* ctx, uint32_t tp_id, uint64_t a, uint64_t b, uint64_t c);
int amni_trace_pop(amni_trace_ctx_t* ctx, amni_trace_event_t* out);
uint32_t amni_trace_count(const amni_trace_ctx_t* ctx);
amni_trace_point_t* amni_trace_find(amni_trace_ctx_t* ctx, uint32_t tp_id);
#endif
