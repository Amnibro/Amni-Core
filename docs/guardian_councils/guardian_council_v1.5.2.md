# Guardian Council — v1.5.2 zk-ML-Inference

Target: 11106 → 11139 (+33)
Lineup: ezkl_prover (ezpr cap) · giza_orion (gzor EQ 0x9128u) · modulus_labs_rockybot (mlrb bitmap) · orai_ai_oracle (oraa cap) · vanna_ai_sql (vnsq EQ 0x5A10u) · spectral_signal (spsl bitmap) · upshot_nft_appraisal (upna cap)

## Architect
Seven-face zk-ML coverage: circuit prover, Starknet inference, DeFi bot, Cosmos AI oracle, text-to-SQL, credit scoring, NFT appraisal. Greenfield after pivots.

## Sentinel
Collision dodges: `spsg` clashed with sops_gw (amni_spsg_t) → pivoted to `spsl`. `giza_gw.h` exists but my target filename `giza_orion_gw.h` is distinct; prefix `gzor` is fresh. Hex pins 9128, 5A10 both pure 0-9/A-F — no brand letter-spellings. Safe.

## Scholar
zk-ML inference is the bridge between LLM outputs and on-chain verifiability. Seven canonical tools: ezkl (Halo2 circuits), Giza/Orion (Cairo-compiled inference), Modulus (RockyBot), ORAI (Cosmos AI oracle network), Vanna (SQL synthesis), Spectral (on-chain credit scoring), Upshot (NFT pricing).

## Engineer
Same .h/.c pair + typed counters + clang @file path. Test delta invariant: 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33.

## Pathfinder
v1.5.3 candidates queued: restaking-libs (eigenlayer_avs, symbiotic_vault, karak_subnetwork, byzantine_restaking, puffer_nufi, etherfi_eigenda, kelp_rseth). Ship this tier first.

## Verdict
5/5 PROCEED.
