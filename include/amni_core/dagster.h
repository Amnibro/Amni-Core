#ifndef AMNI_CORE_DAGSTER_H
#define AMNI_CORE_DAGSTER_H
#include <stdint.h>
#define AMNI_DAGSTER_MAX_ASSETS 16u
#define AMNI_DAGSTER_MAX_DEPS 32u
typedef struct { uint32_t asset_id; uint32_t materialized; } amni_dagster_asset_t;
typedef struct { uint32_t downstream; uint32_t upstream; } amni_dagster_dep_t;
typedef struct { amni_dagster_asset_t assets[AMNI_DAGSTER_MAX_ASSETS]; uint32_t n_assets; amni_dagster_dep_t deps[AMNI_DAGSTER_MAX_DEPS]; uint32_t n_deps; uint32_t materialized; uint32_t rejected_missing_upstream; } amni_dagster_t;
void amni_dagster_init(amni_dagster_t*);
uint32_t amni_dagster_add_asset(amni_dagster_t*, uint32_t);
uint32_t amni_dagster_add_dep(amni_dagster_t*, uint32_t, uint32_t);
uint32_t amni_dagster_materialize(amni_dagster_t*, uint32_t);
#endif
