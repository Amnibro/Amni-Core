# Guardian Council v1.2.9 — ZK-Attestation Libs Tier

**Date:** 2026-04-19
**Target:** 10347 → 10380 (+33)
**Theme:** ZK-attestation / proof-of-personhood sentinels — sismo, clique, holonym, humanity_protocol, gitcoin_passport, polygon_id, proof_of_humanity

## Collision Sweep Outcome

Pre-existing files dropped: worldcoin_gw, civic_gw, galxe_gw, discord_gw, ceramic_gw, spruce_gw, veramo_gw, brightid_gw, idena_gw.

Prefix collision: sprg→spark_gw.

Confirmed-fresh lineup: sismo (smog), clique (clqg), holonym (hlng), humanity_protocol (hmpg), gitcoin_passport (gpag), polygon_id (pigg), proof_of_humanity (pohg).

## Guardians

### Architect — "PoP vs claim-graph ordering"
Sismo/Clique/Holonym/Gitcoin_Passport = claim-graph attestors. Humanity_Protocol/Proof_of_Humanity = biometric PoP. Polygon_ID = bridge between the two.

### Sentinel — "28th consecutive cap/EQ/bitmap rotation"
smog cap, clqg EQ 0xCA11u, hlng bitmap, hmpg cap, gpag EQ 0xEA55u, pigg bitmap, pohg cap. Hex 0-9 A-F strict.

### Scholar — "Domain-specific counters, no cross-module name reuse"
rejected_badge (smog), rejected_attestor (clqg), rejected_credential (hlng), rejected_palm (hmpg — palm-print biometric), rejected_stamp (gpag — passport stamp term), rejected_claim (pigg — polygon_id claim term), rejected_registrant (pohg — PoH registrant term).

### Engineer — "Append after dfns_gw.c; standard 14 files + 3-edit test_kernel.c"
No drift.

### Pathfinder — "v1.3.0 inflection: could pivot to DePIN tier next"
Helium, Filecoin, Akash, Render, Hivemapper, Dimo, Nodle. Many likely pre-existed — sweep mandatory.

## Decision (5-0)

Ship: sismo_gw (smog cap), clique_gw (clqg EQ 0xCA11u), holonym_gw (hlng bitmap), humanity_protocol_gw (hmpg cap), gitcoin_passport_gw (gpag EQ 0xEA55u), polygon_id_gw (pigg bitmap), proof_of_humanity_gw (pohg cap).
