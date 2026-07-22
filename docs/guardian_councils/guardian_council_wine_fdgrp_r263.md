# Guardian Council r263

## Problem
PEER dual-ends / table aliasing; FDTAB_NCTX=16 never freed; exhaust silently keeps wrong g_files.

## Vote
Majority: recycle groups on process death, grow to 48, reclaim on exhaust, normalize tidx.
