# Guardian Council v1.2.4 — AVS-Specific Libs

**Date:** 2026-04-19
**Target:** 10182 → 10215 (+33 passes)

## Lineup (cap/EQ/bitmap rotation)
1. altlayer_gw (altg) — cap — rollup_count_cap
2. arpa_gw (arpg, substitute for espresso pre-existed) — EQ — threshold_id_pin 0xA8BAu
3. witness_chain_gw (wtcg) — bitmap — watcher_type_mask
4. predicate_gw (pdig, pivot from prdg→pardot, pdcg→pydantic, pdtg→polkadot) — cap — policy_count_cap
5. othentic_gw (othg) — EQ — operator_id_pin 0x07E1u
6. eoracle_gw (eorg) — bitmap — feed_type_mask
7. mishti_gw (mtig, pivot from mshg→marshmallow, mhtg→mahotas) — cap — secret_count_cap

## Architect
AVS-specific lane has light overlap: espresso_gw pre-existed (substituted with ARPA — threshold-network MPC AVS). Predicate's prefix space is dense (3 collisions: pardot, pydantic, polkadot). Mishti hit 2 (marshmallow, mahotas). Total: 1 substitution + 2 prefix pivots.

## Sentinel
Final 7 prefixes (altg/arpg/wtcg/pdig/othg/eorg/mtig) all return zero matches. Hex pins 0xA8BAu and 0x07E1u use 0-9 A-F only.

## Scholar
AltLayer (restaked rollups), ARPA (threshold-network MPC AVS), Witness Chain (rollup watchtower AVS), Predicate (compliance-policy AVS), Othentic (multi-AVS framework), eOracle (oracle AVS), Mishti (threshold-cryptography AVS). Comprehensive AVS-category coverage.

## Engineer
Same shape, same ceremony. Append to Makefile after lagrange_gw.c. test_kernel.c 3-edit sequence after test_lagrange_gw. Compile via @file response-file (1523 srcs).

## Pathfinder
Forward horizon: v1.2.5 DA-layer tier (NearDA/Avail-shipped/EigenDA-shipped/Celestia-shipped/0G/Espresso-shipped) — actually most DA already shipped, pivot to L2-rollup tier (Optimism/Arbitrum/zkSync/Linea/Scroll/Mantle/Blast).

## Decision
**UNANIMOUS SHIP** — light pivots; ceremony unchanged.
