## Guardian Council v0.93.0 — Analytics Platforms
Seven product-analytics SDK Sentinels: mixpanel_gw, amplitude_gw, segment_gw, heap_gw, ga4_gw, posthog_gw, pendo_gw.

**Architect**: Six cap-typed gates (property/cohort/destination/selector-depth/dimension/step) plus one range (PostHog feature-flag rollout percent 0-100). Analytics is mostly quota fabric.

**Sentinel**: PostHog range gate is load-bearing — rollout 0 means feature is silently dark, rollout 101 is config bug. Mixpanel property-cap hits the event schema cardinality problem head-on.

**Scholar**: `heap.h` exists (OS-level heap data structure) — base `heap_gw.h` is free and distinct. sgg owned by an earlier module → segment pivots to smg. ga4_gw keeps the numeric-version form; the alternative `ga_gw` is ambiguous with Google Ads SDKs.

**Engineer**: 6 canonical 3-uint32 structs + 1 range (PostHog). Same single-fn gate shape.

**Pathfinder**: v0.94.0 → CDN Providers (cloudflare_gw, fastly_gw, akamai_gw, bunny_gw, cloudfront_gw, stackpath_gw, keycdn_gw) to close the edge-distribution fabric.

**Vote**: 5/5 ship.
