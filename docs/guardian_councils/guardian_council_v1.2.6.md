# Guardian Council v1.2.6 — Account Abstraction Libs Tier

**Date:** 2026-04-19
**Target:** 10248 → 10281 (+33)
**Theme:** ERC-4337 / AA tooling sentinels — zerodev, pimlico, stackup, etherspot, alchemy_aa, banana, candide

## Collision Sweep Outcome

Pre-existing files (dropped): safe_gw, argent_gw, biconomy_gw, gelato_rollup_gw, safeappsdk_gw.

Prefix collisions: cndg→conduit_gw, ptlg→particl_gw, stkr→stackr, stpg→stackpath, argg→argparse.

Confirmed-fresh lineup: zerodev (zdvg), pimlico (pmlg), stackup (stkp), etherspot (etsg), alchemy_aa (alcg), banana (bnng), candide (cdng).

## Guardians

### Architect — "Bundler/paymaster/account primitives form the AA triad"
ZeroDev (kernel modularity) + Pimlico (bundler) + Stackup (paymaster) own the infra layer. Etherspot/Alchemy_AA/Banana/Candide are the wallet-SDK frontier. Order by layer: infra first, wallets second.

### Sentinel — "cap/EQ/bitmap rotation holds 25 tiers"
Pattern: zdvg cap, pmlg EQ 0xB13Du, stkp bitmap, etsg cap, alcg EQ 0xA1C3u, bnng bitmap, cdng cap. Hex pins valid 0-9 A-F only.

### Scholar — "Domain-rooted counter names"
rejected_policy (zdvg), rejected_bundler (pmlg), rejected_paymaster (stkp), rejected_userop (etsg), rejected_account (alcg), rejected_passkey (bnng), rejected_module (cdng). Passkey deliberately chosen for banana (passkey-native AA wallet).

### Engineer — "Standard 14-file ceremony + 3-edit test_kernel.c"
Append after lisk_gw.c. No deviations.

### Pathfinder — "v1.2.7: social-recovery / intent tier likely"
Candidates: cometh, sodium, silius, cyberconnect, lens, farcaster_aa, frame. Collision sweep mandatory — social graph namespaces heavily used.

## Decision (5-0)

Ship: zerodev_gw (zdvg cap), pimlico_gw (pmlg EQ 0xB13Du), stackup_gw (stkp bitmap), etherspot_gw (etsg cap), alchemy_aa_gw (alcg EQ 0xA1C3u), banana_gw (bnng bitmap), candide_gw (cdng cap).
