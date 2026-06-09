# Guardian Council — v1.7.7 MILESTONE DePIN-saturation Sentinel Tier

Date: 2026-04-20
Target: 11931 → 11964 (+33 passes). v1.7.8 crosses 12000.

## Lineup (Cap/EQ/bitmap rotation)
1. nosana_compute_gw (nsco) — cap on AI compute job count
2. storj_pieces_gw (stpc) — EQ pin 0x57A5u on piece-segment magic
3. sia_renter_gw (siar) — bitmap allowlist on renter storage contract bits
4. hopr_cover_gw (hpcv) — cap on cover-traffic packet count
5. deeper_vpn_gw (dpvn) — EQ pin 0xDEEFu on VPN session magic
6. nkn_relay_gw (nkrl) — bitmap allowlist on relay hop bits
7. jackal_storage_gw (jkst) — cap on Jackal Cosmos storage deal count

## Collisions Resolved
- Pyth-pull/Redstone-push/API3-dapi/Umbrella-feeds already shipped → pivot entire tier from Oracle-extended to DePIN-saturation.
- Base names nosana/storj/sia/hopr/jackal all shipped → adopt qualifier forms (compute/pieces/renter/cover/storage).
- nkn and deeper bases free — used deeper_vpn and nkn_relay qualifiers for prefix distinctness.

## Guardians
1. **Architect** — DePIN-saturation is on-strategy; clusters compute/storage/privacy-net primitives at the edge. Approve.
2. **Sentinel** — All 7 prefixes digit-free (nsco/stpc/siar/hpcv/dpvn/nkrl/jkst); all hex pins use 0-9 A-F only; no letter-spelled brand pins. Approve.
3. **Scholar** — Cap/EQ/bitmap rotation honored (cap-EQ-bitmap-cap-EQ-bitmap-cap). 33-pass budget matches prior tiers. Approve.
4. **Engineer** — Single-file shims, fixed-size struct, zero heap, ternary gates, typed rejection counters `rejected_<term>_<prefix>`. Approve.
5. **Pathfinder** — One tier from 12000 milestone. Restaking-extended held in reserve for v1.7.8 to cross the threshold cleanly. Approve.

**Verdict:** 5-0 GO. Ship.
