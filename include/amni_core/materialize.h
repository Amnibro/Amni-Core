#ifndef AMNI_CORE_MATERIALIZE_H
#define AMNI_CORE_MATERIALIZE_H
#include <stdint.h>
#define AMNI_MZ_MAX_VIEWS 16u
typedef struct { uint32_t view_id; uint32_t last_refresh; } amni_mz_view_t;
typedef struct { amni_mz_view_t views[AMNI_MZ_MAX_VIEWS]; uint32_t n_views; uint32_t now; uint32_t freshness_window; uint32_t queries; uint32_t rejected_stale_view; } amni_mz_t;
void amni_mz_init(amni_mz_t*, uint32_t);
uint32_t amni_mz_create(amni_mz_t*, uint32_t);
uint32_t amni_mz_refresh(amni_mz_t*, uint32_t);
uint32_t amni_mz_query(amni_mz_t*, uint32_t);
uint32_t amni_mz_advance(amni_mz_t*, uint32_t);
#endif
