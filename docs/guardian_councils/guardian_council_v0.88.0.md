## Guardian Council v0.88.0 — Notification Channels
Seven notifier SDK Sentinels: slack_gw, pagerduty_gw, opsgenie_gw, victorops_gw, msteams_gw, discord_gw, mattermost_gw.

**Architect**: Each notifier gets a single-fn gate typed to the axis most abused in production — rate, severity mask, team fan-out, routing-key length, card-depth, embed count, post byte ceiling. One counter per module. No heap.

**Sentinel**: Severity bitmap for PagerDuty is the only non-range shape; mask `0xF` accepts info/warning/error/critical. Length-pin gate for VictorOps routing-key pattern (stale keys are a real prod failure mode).

**Scholar**: mmg is owned by mimir, msg generic, dsg owned, opg owned by opa → dodge to mmtg/mtg/dcg/ogg. Slack has webhook rate limits; PagerDuty events-v2 uses numeric severity; VictorOps routing keys are fixed-length tokens.

**Engineer**: Consistent `uint32_t` counters. Ternary single-line accept/reject. Fixed-size struct. No dynamic allocation.

**Pathfinder**: v0.89.0 → Chat Automation (rundeck_gw, stackstorm_gw, n8n_gw, zapier_gw, make_gw, pipedream_gw, integromat_gw) to continue automation fabric.

**Vote**: 5/5 ship.
