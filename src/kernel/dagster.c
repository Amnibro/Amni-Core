#include "amni_core/dagster.h"
static amni_dagster_asset_t* amdgs_find(amni_dagster_t* d, uint32_t aid){ for(uint32_t i=0u;i<d->n_assets;++i) if(d->assets[i].asset_id==aid) return &d->assets[i]; return 0; }
void amni_dagster_init(amni_dagster_t* d){ d->n_assets=0u; d->n_deps=0u; d->materialized=0u; d->rejected_missing_upstream=0u; }
uint32_t amni_dagster_add_asset(amni_dagster_t* d, uint32_t aid){
  if(d->n_assets>=AMNI_DAGSTER_MAX_ASSETS) return 0u;
  d->assets[d->n_assets].asset_id=aid; d->assets[d->n_assets].materialized=0u; ++d->n_assets; return 1u;
}
uint32_t amni_dagster_add_dep(amni_dagster_t* d, uint32_t downstream, uint32_t upstream){
  if(d->n_deps>=AMNI_DAGSTER_MAX_DEPS) return 0u;
  d->deps[d->n_deps].downstream=downstream; d->deps[d->n_deps].upstream=upstream; ++d->n_deps; return 1u;
}
uint32_t amni_dagster_materialize(amni_dagster_t* d, uint32_t aid){
  amni_dagster_asset_t* a=amdgs_find(d,aid); if(!a) return 0u;
  for(uint32_t i=0u;i<d->n_deps;++i) if(d->deps[i].downstream==aid){
    amni_dagster_asset_t* up=amdgs_find(d,d->deps[i].upstream);
    if(!up || !up->materialized){ ++d->rejected_missing_upstream; return 0u; }
  }
  a->materialized=1u; ++d->materialized; return 1u;
}
