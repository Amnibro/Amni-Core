---
version: v1.4.3
tier: ZK-Identity / Private-Credentials Libs
date: 2026-04-19
---

# Guardian Council v1.4.3 — ZK-Identity / Private-Credentials

## Architect
Six bases already shipped (polygonid/plig, polygon_id/pigg, worldcoin/wldg, humanode/hmng, sismo/smog, gitcoin_passport/gpag). Ship 7 identity-layer variants: polygon_id_v3, worldcoin_orb, semaphore_protocol, humanode_bio, sismo_connect, disco_xyz, gitcoin_stamp.

## Sentinel
Grep confirms zero collisions on piv3/wcog/smpg/hmbi/smcn/dxyz/gtsp. Filename globs confirm all 7 variant files fresh. Counter field names rejected_claim_piv3 / rejected_orbenrol_wcog / rejected_semagroup_smpg / rejected_bioenrol_hmbi / rejected_sismoclaim_smcn / rejected_disccredmask_dxyz / rejected_stampissue_gtsp distinct. Hex pins 0x0180u and 0x515Cu use 0-9 A-F only.

## Scholar
Polygon ID v3 = next-gen self-sovereign identity spec. Worldcoin Orb = biometric device attestation flow. Semaphore Protocol = zk group-membership signaling. Humanode Bio = liveness-gated biometric enrolment. Sismo Connect = aggregated zk data gem claim. Disco.xyz = data backpack verifiable credentials. Gitcoin Stamp = individual verifiable credential within Passport.

## Engineer
Shape rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap → 33 test delta. Targets 10809 → 10842.

## Pathfinder
Majority holds. Ship v1.4.3. Next: v1.4.4 — DAO-Tooling Libs (snapshot_x, tally_dao, aragon_osx, boardroom_api, safe_multisig_guard, llama_xyz, goldsky_subgraph).

## Locked Lineup
1. polygon_id_v3_gw — piv3 — cap — claim_issue / rejected_claim_piv3
2. worldcoin_orb_gw — wcog — EQ 0x0180u — orb_enrol / rejected_orbenrol_wcog
3. semaphore_protocol_gw — smpg — bitmap — sema_group / rejected_semagroup_smpg
4. humanode_bio_gw — hmbi — cap — bio_enrol / rejected_bioenrol_hmbi
5. sismo_connect_gw — smcn — EQ 0x515Cu — sismo_claim / rejected_sismoclaim_smcn
6. disco_xyz_gw — dxyz — bitmap — disco_cred / rejected_disccredmask_dxyz
7. gitcoin_stamp_gw — gtsp — cap — stamp_issue / rejected_stampissue_gtsp
