# Guardian Council — v1.8.0 Rollup-stacks Sentinel Tier (opens 1.8.x line)

Date: 2026-04-20
Target: 12030 → 12063 (+33). First tier of 1.8.x minor line, post-12k milestone.

## Lineup (Cap/EQ/bitmap rotation)
1. op_stack_gw (opst) — cap on OP-Stack chain count
2. arbitrum_orbit_gw (aorb) — EQ pin 0xA7B1u on Arbitrum Orbit magic
3. polygon_cdk_gw (pgck) — bitmap on Polygon CDK component bits
4. zksync_stack_gw (zkss) — cap on ZK-Stack chain count
5. scroll_morph_gw (scmp) — EQ pin 0x5C70u on Scroll/Morph shared magic
6. taiko_preconf_gw (tkpc) — bitmap on Taiko preconf bits
7. cartesi_rollup_gw (ctrl) — cap on Cartesi rollup dapp count

## Collisions Resolved
- arbitrum / arbitrum_nitro shipped → arbitrum_orbit.
- polygonid / polygon_id / polygon_id_v3 / polygon_zkevm shipped → polygon_cdk.
- zksync / zksync_era_era shipped → zksync_stack.
- scroll / scroll_canvas shipped → scroll_morph.
- taiko_based already shipped (prefix collision too) → taiko_preconf (prefix tkpc).
- cartesi shipped → cartesi_rollup.
- op_stack entirely new.

## Guardians
1. **Architect** — Rollup-stacks complements prior sequencer / DA / ZK-rails tiers. Approve.
2. **Sentinel** — Prefixes digit-free (opst/aorb/pgck/zkss/scmp/tkpc/ctrl); hex pins 0xA7B1u, 0x5C70u valid and unique. Approve.
3. **Scholar** — Cap/EQ/bitmap rotation honored. Approve.
4. **Engineer** — Pattern unchanged; typed rejected counters retained. Approve.
5. **Pathfinder** — Steady cadence into 1.8.x. Approve.

**Verdict:** 5-0 GO. Ship.
