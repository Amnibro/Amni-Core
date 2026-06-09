# Guardian Council v1.2.8 — Wallet-Auth Libs Tier

**Date:** 2026-04-19
**Target:** 10314 → 10347 (+33)
**Theme:** Wallet-auth / key-management sentinels — privy, web3auth, magic, torus, lit_protocol, turnkey, dfns

## Collision Sweep Outcome

Prefix collision: torg→tor_gw. Filenames all fresh.

Confirmed-fresh lineup: privy (prvg), web3auth (w3ag), magic (mgcg), torus (trsg), lit_protocol (litg), turnkey (tkyg), dfns (dfng).

## Guardians

### Architect — "Social-login → MPC ordering"
Privy/Web3Auth/Magic (social-login embedded wallets) → Torus/Lit/Turnkey/DFNS (MPC + threshold signers). Clean layer separation.

### Sentinel — "27th consecutive cap/EQ/bitmap rotation"
prvg cap, w3ag EQ 0xFA30u, mgcg bitmap, trsg cap, litg EQ 0xB17Cu, tkyg bitmap, dfng cap. Hex 0-9 A-F strict.

### Scholar — "Domain-specific counters: distinguish torus shard from lisk node"
rejected_login (prvg), rejected_social (w3ag), rejected_provider (mgcg), rejected_share (trsg, Torus SSS term), rejected_action (litg, Lit Actions term), rejected_signer (tkyg, turnkey MPC term), rejected_wallet (dfng).

### Engineer — "Append after khalani_gw.c; 3-edit test_kernel.c"
Standard 14 files, @file response-file compile.

### Pathfinder — "v1.2.9: ZK-attestation tier"
Sismo, Clique, Galxe, Holonym, Worldcoin, Humanity_Protocol, Civic. Sismo especially contested.

## Decision (5-0)

Ship: privy_gw (prvg cap), web3auth_gw (w3ag EQ 0xFA30u), magic_gw (mgcg bitmap), torus_gw (trsg cap), lit_protocol_gw (litg EQ 0xB17Cu), turnkey_gw (tkyg bitmap), dfns_gw (dfng cap).
