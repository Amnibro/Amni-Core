# Guardian Council — v1.0.86 Decentralized Compute / Distributed Infra

**Scope:** Ship 7 decentralized compute sentinel shims: akash_gw, golem_gw, ankr_gw, threefold_gw, iexec_gw, fluxnet_gw (Flux Cloud), livepeer_gw. Expect 9258 → 9291 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: akash (akhg cap deployment-count), golem (glmg EQ requestor-pin), ankr (ankg bitmap endpoint-mask), threefold (tfdg cap node-count), iexec (iexg EQ worker-pool-pin), fluxnet (flnt bitmap tier-mask), livepeer (lvpg cap orchestrator-count).

## Sentinel
Two pivots needed:
- **ankr**: `akrg` taken by autokeras_gw. Pivot to **ankg**.
- **flux**: file `flux_gw.h` taken by FLUX image model + prefix `flxg` taken by flax_gw. Rename file to **fluxnet_gw** with prefix **flnt** (Flux Network).
Hex pins: golem 0x601Eu (GOL-E hex-safe), iexec 0x1E7Cu (IE(X)C hex-safe — X not hex so arbitrary). Masks default 0xFFu.

## Scholar
All seven are decentralized compute / distributed infra networks. Akash (decentralized container cloud), Golem (P2P compute via requestors), Ankr (multi-chain RPC endpoints), ThreeFold (grid of farmer nodes), iExec (worker pools for off-chain compute), Flux Network (tier-based nodes: Cumulus/Nimbus/Stratus), Livepeer (video transcoding orchestrators).

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.87 Decentralized ML / AI Networks** (bittensor_gw, gensyn_gw, oceanprotocol_gw, fetchai_gw, singularitynet_gw, cortex_gw, render_gw).

**Verdict: Unanimous. Ship v1.0.86.**
