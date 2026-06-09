## Guardian Council v0.90.0 — Ticketing Systems
Seven ticketing SDK Sentinels at the big 0.90 milestone: jira_gw, servicenow_gw, zendesk_gw, freshdesk_gw, linear_gw, github_issues_gw, gitlab_issues_gw.

**Architect**: Mix of shapes — cap-typed for most (comments, macros, agents, labels, epic depth), bitmap for ServiceNow priority (1=p1/2=p2/4=p3/8=p4 mask), range for Linear cycle duration (days min/max).

**Sentinel**: ServiceNow priority bitmap is the sharpest gate here — misclassified priorities escalate past SLO thresholds and wake on-call. Linear cycle range prevents "forever sprints" that hide WIP decay.

**Scholar**: sng owned by singer_gw → servicenow pivots to svng. fdg owned by fluentd_gw → freshdesk pivots to frdg. All base names clear. github_issues / gitlab_issues are composite base names — `_gw` suffix keeps the platform_entity form readable.

**Engineer**: Two structs carry extra fields — servicenow (priority_mask), linear (min_days/max_days). Rest stay the canonical 3-uint32 shape.

**Pathfinder**: v0.91.0 → Identity Providers (okta_gw, auth0_gw, keycloak_gw, azuread_gw, onelogin_gw, ping_identity_gw, jumpcloud_gw) to complete the SaaS-fabric spine.

**Vote**: 5/5 ship.
