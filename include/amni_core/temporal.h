#ifndef AMNI_CORE_TEMPORAL_H
#define AMNI_CORE_TEMPORAL_H
#include <stdint.h>
#define AMNI_TEMPORAL_MAX_EVENTS 32u
typedef struct { uint32_t seq; uint32_t event_type; } amni_temporal_event_t;
typedef struct { amni_temporal_event_t events[AMNI_TEMPORAL_MAX_EVENTS]; uint32_t n_events; uint32_t last_seq; uint32_t appended; uint32_t rejected_event_out_of_order; } amni_temporal_t;
void amni_temporal_init(amni_temporal_t*);
uint32_t amni_temporal_append(amni_temporal_t*, uint32_t, uint32_t);
#endif
