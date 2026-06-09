# Guardian Council v0.95.0 - Feature Flag SDKs

## Modules
launchdarkly_gw, split_gw, unleash_gw, flagsmith_gw, growthbook_gw, configcat_gw, statsig_gw

## Council
- **Architect**: Mirror v0.94.0 layout (single .h/.c, fixed arrays, typed rejected_* counters). Yes.
- **Sentinel**: Diversify gate shapes — variation cap, treatment bitmap, strategy depth cap, trait range, variant length pin, targeting rule cap, eval depth cap. Yes.
- **Scholar**: Audit collisions: spg owned by spinnaker → split → sptg; ssg owned by sealed_secrets → statsig → stsig. Yes.
- **Engineer**: Reuse Scoop LLVM clang + extract_srcs.awk pipeline; +35 tests expected. Yes.
- **Pathfinder**: Nominate v0.96.0 → A/B Testing Platforms (optimizely_gw, vwo_gw, abtasty_gw, kameleoon_gw, convert_gw, sitespect_gw, dynamic_yield_gw).

## Vote
5/5 ship. Pivots: spg→sptg, ssg→stsig.
