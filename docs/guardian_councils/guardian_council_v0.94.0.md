## Guardian Council v0.94.0 — CDN Providers
Seven edge CDN SDK Sentinels: cloudflare_gw, fastly_gw, akamai_gw, bunny_gw, cloudfront_gw, stackpath_gw, keycdn_gw.

**Architect**: One range gate (Cloudflare worker CPU ms), five cap gates (VCL depth, edge rules, purge count, invalidation count, POP count), one length pin (KeyCDN zone alias). Edge fabric is quota-dominated.

**Sentinel**: Cloudflare CPU ms range catches both "runaway loop" (above max) and "never executed / kill-switched" (below min). Bunny/CloudFront purge-count caps prevent the classic "purge-everything" accidents that spike origin load.

**Scholar**: Four prefix pivots — cfg owned by codefresh → clfg, akg owned by akeyless → akmg, spg owned by spinnaker → stpg, kdg owned by prior module → kcng. All 7 base names clear.

**Engineer**: 5 canonical cap structs, 1 range (cloudflare), 1 length-pin (keycdn). Same single-fn gate shape.

**Pathfinder**: v0.95.0 → Feature Flag SDKs (launchdarkly_gw, split_gw, unleash_gw, flagsmith_gw, growthbook_gw, configcat_gw, statsig_gw) to complete the rollout-fabric.

**Vote**: 5/5 ship.
