#ifndef AMNI_CORE_TEMPO_H
#define AMNI_CORE_TEMPO_H
#include <stdint.h>
#define AMNI_TEMPO_MAX_TRACES 32u
typedef struct { uint32_t trace_id; uint32_t timestamp; } amni_tempo_trace_t;
typedef struct { amni_tempo_trace_t traces[AMNI_TEMPO_MAX_TRACES]; uint32_t n_traces; uint32_t now; uint32_t window; uint32_t fetched; uint32_t rejected_outside_window; } amni_tempo_t;
void amni_tempo_init(amni_tempo_t*, uint32_t);
uint32_t amni_tempo_advance(amni_tempo_t*, uint32_t);
uint32_t amni_tempo_store(amni_tempo_t*, uint32_t);
uint32_t amni_tempo_fetch(amni_tempo_t*, uint32_t);
#endif
