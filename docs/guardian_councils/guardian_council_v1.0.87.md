# Guardian Council — v1.0.87 Decentralized ML / AI Networks

**Scope:** Ship 7 decentralized ML/AI network sentinel shims: bittensor_gw, gensyn_gw, oceanprotocol_gw, fetchai_gw, singularitynet_gw, cortex_gw, render_gw. Expect 9291 → 9324 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: bittensor (bttg cap subnet-count), gensyn (gsng EQ node-id-pin), oceanprotocol (ocpg bitmap datatoken-mask), fetchai (ftag cap agent-count), singularitynet (sgng EQ service-pin), cortex (ctxg bitmap model-type-mask), render (rndg cap frame-count).

## Sentinel
One pivot: **fetchai** `fchg` taken by fast_check_gw (fuzzing framework). Pivot to **ftag** (FeTchAi Gateway). Hex pins: gensyn 0x6E59u (GENSY hex-safe), singularitynet 0x5164u (SGNG hex-safe). Masks default 0xFFu. Caps: bttg 32u, ftag 40u, rndg 48u.

## Scholar
All seven are real decentralized AI/ML networks. Bittensor has subnets (rooted network of machine-learning submarkets). Gensyn distributes training across heterogeneous compute via node-id verifiers. Ocean Protocol has datatokens (one per dataset). Fetch.ai spawns autonomous agents. SingularityNET exposes AI services on-chain. Cortex runs AI inference on-chain (model-types bitmap). Render Network transcodes GPU frames.

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.88 Decentralized Privacy / Mixnet Libs** (tor_gw, i2p_gw, nym_gw, hopr_gw, mysterium_gw, orchid_gw, sentinel_gw).

**Verdict: Unanimous. Ship v1.0.87.**
