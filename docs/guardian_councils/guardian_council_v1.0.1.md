# Guardian Council v1.0.1 - Cloud DBs

## Modules
planetscale_gw, neon_gw, supabase_gw, firebase_gw, fauna_gw, dynamodb_gw, cosmosdb_gw

## Council
- **Architect**: Same single .h/.c layout, fixed arrays, typed counters. Yes.
- **Sentinel**: Diversify gate shapes — branch range, autosuspend cap, policy depth cap, listener cap, query depth cap, WCU range, RU length pin. Yes.
- **Scholar**: Audit collisions: nng owned by n8n_gw, fbg owned by fluentbit_gw → neon→nong, firebase→fbsg. Yes.
- **Engineer**: Reuse Scoop LLVM clang + extract_srcs.awk pipeline; +35 tests expected. Yes.
- **Pathfinder**: Nominate v1.0.2 → Time Series DBs (influxdb_gw, timescaledb_gw, questdb_gw, victoriametrics_gw, m3db_gw, druid_gw, kdb_gw).

## Vote
5/5 ship. Pivots: nng→nong, fbg→fbsg.
