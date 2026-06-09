#ifndef AMNI_CORE_TYPESENSE_H
#define AMNI_CORE_TYPESENSE_H
#include <stdint.h>
#define AMNI_TS_MAX_FACETS 8u
typedef struct { uint32_t facet_id; uint32_t values_seen; uint32_t cap; } amni_ts_facet_t;
typedef struct { amni_ts_facet_t facets[AMNI_TS_MAX_FACETS]; uint32_t n_facets; uint32_t indexed; uint32_t rejected_facet_overflow; } amni_ts_t;
void amni_ts_init(amni_ts_t*);
uint32_t amni_ts_register(amni_ts_t*, uint32_t, uint32_t);
uint32_t amni_ts_facet(amni_ts_t*, uint32_t);
#endif
