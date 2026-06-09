# Guardian Council v0.62.0 "Pipeline/ETL"

## Proposals
- **Architect**: 7 pairs — originally kubeflow + airbyte + meltano + fivetran + stitch + hightouch + singer.
- **Sentinel**: block-exec ordering (mg), connector auth refresh (abt), tap→target manifest (mlt), incremental cursor advance (ftn), rowcount delta guard (stc), destination schema (htc), record/state alternation (sng).
- **Scholar**: `kubeflow.h` already owned (amni_kubeflow_*). Swap kubeflow → mage (amni_mg_*). All 7 prefixes clean vs 462 headers.
- **Engineer**: Zero comments/blanks, ternaries, typed rejection counters.
- **Pathfinder**: Next — Feature Store (feast, hopsworks, tecton, featureform, rasgo, continual, bytewax).

## Decision
Unanimous ship with kubeflow → mage swap.
