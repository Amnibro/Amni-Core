# Guardian Council r317

## Problem
Post-NLS wall: HB wait → intentional `ud2` @ ntdll+0x6e6b8 with stack `c000007b` → SPAWN-KILL. set_event still 0. r314 QEMU once reached `RtlGetLocaleFileMappingAddress` #PF at ntdll past-SOI; r315 broad ZP regressed free-scan.

## Approaches
| Guardian | Proposal |
|----------|----------|
| Architect | Gate high-VA ZP to ntdll/PE-module bands only; premap SOI tail |
| Sentinel | Do not ZP `7fff…` free-scan probes; log R317-ZP narrowly |
| Scholar | Root in RtlGetLocaleFileMappingAddress / NLS globals @ ntdll+0x99970 |
| Engineer | Alias ntdll + BSS0; seed NLSGLOB; refuse unmap of NLS base |
| Pathfinder | Prefer clean PE ntdll @ 0x170000000 — tried; dual-map (code stays @ 6ffffff) |

## Vote
Majority: **Engineer + Scholar + Architect** — alias-only, BSS0, NLS global seed, NLS-KEEP on unmap, gated ZP.
Pathfinder preferred-base path recorded as proved dual-map, not default.

## Ship
r317 / r317b / r317c / r317d as sequenced.
