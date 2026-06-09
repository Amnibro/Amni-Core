# Guardian Council v1.8.4 — Modular-Execution Sentinel Tier
Date: 2026-04-20

## Lineup
1. fuel_vm_gw (fuvm, cap) — FuelVM UTXO parallel execution cap
2. fluent_vm_gw (flvm, EQ 0xF1E7u) — Fluent blended-execution pin
3. movement_labs_gw (mvmt, bitmap) — Movement Labs Aptos-MoveVM bitmap
4. initia_omni_gw (inom, cap) — Initia OmniTx rollup cap
5. berachain_pol_gw (bera, EQ 0xBE2Au) — Berachain Proof-of-Liquidity pin
6. sei_parallel_gw (seip, bitmap) — Sei parallel-EVM bitmap
7. monad_parallel_gw (mnpr, cap) — Monad pipelined-EVM cap

## Council Proposals
- **Architect**: fluent_vm pivot dodges fluentd/fluentbit log-shippers. Digit-free prefixes enforced — sei_v2 → sei_parallel, movement_m2 → movement_labs.
- **Sentinel**: Hex 0xF1E7u (fluent), 0xBE2Au (bera) — both 0-9/A-F only, unique vs prior tiers.
- **Scholar**: Modular-execution corridor captures the 2025-26 parallel-EVM & blended-VM wave: Fuel/Fluent/Movement/Initia/Berachain/Sei/Monad.
- **Engineer**: Fixed-size structs, zero heap, ternary gates, typed rejected_<term>_<prefix> counters.
- **Pathfinder**: +33 passes expected (3 cap × 5 + 2 EQ × 4 + 2 bitmap × 5 = 33). 12162 → 12195.

## Majority
Unanimous 5/5 ship.
