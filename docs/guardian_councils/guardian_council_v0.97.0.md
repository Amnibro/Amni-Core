# Guardian Council v0.97.0 - Customer Data Platforms

## Modules
rudderstack_gw, snowplow_gw, mparticle_gw, treasure_data_gw, tealium_gw, blueshift_gw, hightouch_gw

## Council
- **Architect**: Same single .h/.c layout, fixed arrays, typed counters. Yes.
- **Sentinel**: Diversify gate shapes — destination cap, schema validation count, identity precedence range, segment depth cap, tag bitmap, campaign tier length pin, sync row cap. Yes.
- **Scholar**: Audit collisions: mpg owned by mixpanel → mparticle→mptg; `hightouch.h` exists (htc_ prefix) → use hightouch_gw.h form with htg_ prefix. Yes.
- **Engineer**: Reuse Scoop LLVM clang + extract_srcs.awk pipeline; +35 tests expected. Yes.
- **Pathfinder**: Nominate v0.98.0 → Marketing Automation (marketo_gw, hubspot_gw, pardot_gw, eloqua_gw, activecampaign_gw, klaviyo_gw, iterable_gw).

## Vote
5/5 ship. Pivots: mpg→mptg; base hightouch→hightouch_gw.
