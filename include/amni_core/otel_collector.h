#ifndef AMNI_CORE_OTEL_COLLECTOR_H
#define AMNI_CORE_OTEL_COLLECTOR_H
#include <stdint.h>
#define AMNI_OTEL_BATCH_SIZE 32u
typedef struct { uint32_t spans[AMNI_OTEL_BATCH_SIZE]; uint32_t n_spans; uint32_t flushes; uint32_t exported; uint32_t rejected_batch_full; } amni_otel_t;
void amni_otel_init(amni_otel_t*);
uint32_t amni_otel_record(amni_otel_t*, uint32_t);
uint32_t amni_otel_flush(amni_otel_t*);
#endif
