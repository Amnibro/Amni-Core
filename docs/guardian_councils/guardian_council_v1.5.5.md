# Guardian Council — v1.5.5 MEV-Libs

Target: 11205 → 11238 (+33)
Lineup: flashbots_mev_boost (fbmb cap) · jito_solana_bundler (jtsb EQ 0x71D0u) · cow_protocol_mev_blocker (cpmb bitmap) · blocknative_mev_share (bnms cap) · eden_bundle (edbl EQ 0xEDB1u) · bloxroute_guard (bxrg bitmap) · manifold_xyz_pbs (mxpb cap)

## Architect
MEV seven-face: Flashbots MEV-Boost relay, Jito Solana bundler, CoW MEV Blocker RPC, Blocknative MEV-Share, Eden bundle submission, bloXroute guard RPC, Manifold XYZ PBS validator.

## Sentinel
Collision dodge: `eden_rpc_gw` pre-exists (amni_edng_t) → pivoted eden_rpc → eden_bundle (edbl). Distinct filename, fresh prefix, both verified clean. Hex pins 0x71D0u (jito) + 0xEDB1u (eden) pure 0-9/A-F. Safe.

## Scholar
MEV extraction (and prevention) is canonical L1/L2 infra. Flashbots runs ~90% of ETH blocks via relays. Jito owns Solana MEV. CoW MEV Blocker protects users from sandwich. Blocknative surfaces pending mempool. Eden was early private-tx. bloXroute gateway. Manifold PBS for new-gen validator sep.

## Engineer
Same invariants. +33 delta holds. Three base variants dodged (flashbots_gw, jito_gw, cowswap_gw + cow_protocol_gw + cow_protocol_ethflow_gw, manifold_gw) — my filenames all distinct.

## Pathfinder
v1.5.6 candidates: Account-abstraction (biconomy_aa, stackup_paymaster, alchemy_account_kit, zerodev_kernel, pimlico_bundler, etherspot_skandha, safe_account_abstraction).

## Verdict
5/5 PROCEED.
