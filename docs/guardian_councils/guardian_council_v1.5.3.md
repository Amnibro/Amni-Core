# Guardian Council — v1.5.3 Restaking-Libs

Target: 11139 → 11172 (+33)
Lineup: eigenlayer_avs (elav cap) · symbiotic_vault (symv EQ 0x5AB10u&0xFFFFu→0xAB10u) · karak_subnetwork (krsn bitmap) · byzantine_restaking (byzr cap) · puffer_nufi (pfnf EQ 0xFEED0u&0xFFFFu→0xFEE0u) · etherfi_eigenda (efed bitmap) · kelp_rseth (klrs cap)

## Architect
Restaking is the dominant 2026 primitive — seven-face coverage: EigenLayer AVS, Symbiotic vault, Karak subnetwork, Byzantine restake, Puffer NuFi LST, EtherFi EigenDA, Kelp rsETH. Base `eigenlayer_gw/symbiotic_gw/karak_gw/etherfi_gw/kelp_gw` pre-exist; my variant filenames `_avs/_vault/_subnetwork/_eigenda/_rseth` are distinct.

## Sentinel
Hex pins 0xAB10u (symbiotic vault id) and 0xFEE0u (puffer nufi id) — pure 0-9/A-F. No brand letter-spellings. Safe.

## Scholar
Restaking flows: ETH → LST (stETH/swETH/mETH) → LRT (rsETH/eETH/pufETH) → AVS operator registration → slashing conditions. Each module gates a unique phase.

## Engineer
Same invariants. +33 delta, 3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5.

## Pathfinder
v1.5.4 candidates: LRT-market (pendle_yield, kelp_grand, swell_rswellx, etherfi_liquid, renzo_ezeth, puffer_pufeth, ionic_protocol).

## Verdict
5/5 PROCEED.
