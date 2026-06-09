#ifndef AMNI_CORE_MIMIR_H
#define AMNI_CORE_MIMIR_H
#include <stdint.h>
#define AMNI_MIMIR_MAX_SERIES 64u
typedef struct { uint32_t metric_id; uint32_t labelset_hash; } amni_mimir_series_t;
typedef struct { amni_mimir_series_t series[AMNI_MIMIR_MAX_SERIES]; uint32_t n_series; uint32_t cardinality_cap; uint32_t writes; uint32_t rejected_cardinality_exceeded; } amni_mimir_t;
void amni_mimir_init(amni_mimir_t*, uint32_t);
uint32_t amni_mimir_write(amni_mimir_t*, uint32_t, uint32_t);
#endif
