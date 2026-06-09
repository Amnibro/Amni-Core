## Guardian Council v0.89.0 — Chat Automation
Seven automation-platform SDK Sentinels: rundeck_gw, stackstorm_gw, n8n_gw, zapier_gw, make_gw, pipedream_gw, integromat_gw.

**Architect**: Each platform gets a cap-typed gate on the axis most likely to runaway — job concurrency, rule chain depth, workflow node count, zap step cap, module-per-scenario, source-file budget, operation count.

**Sentinel**: All seven are cap-shape Sentinels; automation fabric is dominated by "how big can this get before it DoSes itself". No need for ranges here.

**Scholar**: ssg owned by sealed_secrets, zpg owned by zipkin → pivots to stsg/zapg. n8n can't take an n prefix cleanly so nng reads "n-engine". Integromat (now Make) kept for compat; pipedream uses pdmg not pdg (pagerduty owns pdg).

**Engineer**: Single-fn each. `uint32_t` throughout. No heap.

**Pathfinder**: v0.90.0 → Ticketing Systems (jira_gw, servicenow_gw, zendesk_gw, freshdesk_gw, linear_gw, github_issues_gw, gitlab_issues_gw) — the ops-fabric completion.

**Vote**: 5/5 ship.
