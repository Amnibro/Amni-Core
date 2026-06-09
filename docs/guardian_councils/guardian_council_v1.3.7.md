## Guardian Council — v1.3.7 Oracle / Price-Feed DePIN Libs (2026-04-20)

### Architect
Pathfinder list names 7 oracle-feed variants. Sweep finds the *base* names (chainlink, pyth, redstone, api3, tellor, band, dia) ALL pre-existing as _gw modules, but the variant filenames (chainlink_feeds_expanded, pyth_pull, redstone_modular, api3_dapi, tellor_optimistic, band_feeds, dia_xylox) are all fresh. Proceed with variant names.

### Sentinel
Big prefix pivot load — every base prefix is owned: clhg (chainlink), pthg (pyth), rdsg (redstone), ap3g (api3), tllg (tellor), bndg (band), diag (dia). Use: clfe / pthp / rstm / ap3d / tllo / bnfg / dxyl. Counter pivots: rejected_module owned by candide/safe/spark/torch_pruning → use `rejected_module_rstm`. rejected_dapi_count owned by api3_gw → use `rejected_dapi_count_ap3d`. Remaining counters (rejected_expanded_feed / rejected_pull / rejected_dispute / rejected_feeds / rejected_xylox) all fresh.

### Scholar
Hex pin plan: Pyth-pull EQ `0xBD7Au` (bid-ask hex 0-9 A-F only). Tellor-optimistic EQ `0x707Eu` (arbitrator-like). Both safe.

### Engineer
Shape rotation holds cap/EQ/bitmap/cap/EQ/bitmap/cap → 3×5 + 2×4 + 2×5 = 33 new passes. Target 10611 → 10644.

### Pathfinder
Prediction for v1.3.8: **cross-chain bridge / messaging variants** tier — wormhole_ntt, layerzero_v2, axelar_its, hyperlane_v3, ccip_universal, celer_im, connext_amarok.

### Vote
Unanimous 5/5. Ship.
