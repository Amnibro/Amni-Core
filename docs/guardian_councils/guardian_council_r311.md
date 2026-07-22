# Guardian Council r311 — preferred base

## Problem
PE preferred bases ~0x170000000 MAP_FIXED returned unbacked VAs → MAP-EMPTY → low remap + huge reloc.

## Vote
Engineer: force high FIXED backing via pool; never ghost-return.
Sentinel: do not change low FIXED (identity memset path).
**Ship r311c high-only FIXED-POOL.** Residual: c000007b after 3 preferred maps.
