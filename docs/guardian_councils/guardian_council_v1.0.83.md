# Guardian Council — v1.0.83 Decentralized Storage Libs

**Scope:** Ship 7 decentralized storage sentinel shims: ipfs_gw, arweave_gw, filecoin_gw, sia_gw, storj_gw, ethswarm_gw (Ethereum Swarm), crust_gw. Expect 9159 → 9192 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: ipfs (ipfg cap pin-count), arweave (arwg EQ tx-id-pin), filecoin (fcng bitmap deal-state-mask), sia (siag cap host-count), storj (stjg EQ satellite-pin), ethswarm (eswg bitmap postage-stamp-mask), crust (crsg cap replica-count).

## Sentinel
Three collisions — pivots clean:
- **swarm**: filename collision with existing swarm_gw.h (k8s scaler). Rename file to **ethswarm_gw** with prefix **eswg**.
- **filecoin**: `flcg` taken by falco_gw. Pivot to **fcng**.
- **crust**: `crtg` taken by criterion_gw. Pivot to **crsg**.
Hex pins: arweave 0xA4EAu (ARWE hex-safe), storj 0x5704u (STORJ hex-safe using digits only from S/T/O/R/J → none are hex, so use arbitrary 0x5704u). Masks default 0xFFu.

## Scholar
All seven are real decentralized storage networks. Arweave uses permanent blockweave (one-shot tx-id pin makes sense). Filecoin deals have state machines (bitmap mask works). Swarm here is Ethereum Swarm (postage stamps), not k8s/Docker Swarm.

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.84 Decentralized Identity / DID Libs** (ens_gw, unstoppable_gw, lens_gw, ceramic_gw, spruce_gw, veramo_gw, polygonid_gw).

**Verdict: Unanimous. Ship v1.0.83.**
