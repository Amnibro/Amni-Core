#ifndef AMNI_CORE_TIMESCALE_H
#define AMNI_CORE_TIMESCALE_H
#include <stdint.h>
#define AMNI_TSC_MAX 16u
typedef struct { uint32_t chunk_id; uint32_t t_start; uint32_t t_end; } amni_tsc_chunk_t;
typedef struct { amni_tsc_chunk_t c[AMNI_TSC_MAX]; uint32_t n; uint32_t matched; uint32_t rejected_chunk_out_of_range; } amni_tsc_t;
void amni_tsc_init(amni_tsc_t* t);
uint32_t amni_tsc_add(amni_tsc_t* t, uint32_t chunk_id, uint32_t t_start, uint32_t t_end);
uint32_t amni_tsc_lookup(amni_tsc_t* t, uint32_t chunk_id, uint32_t ts);
#endif
