# Guardian Council: r262 PEER same-pipe reply steal

## Problem
r261 disproved pipe UAF. Steal remains: `UXW fd=18 pi=13 len=0x40` then `STR fd=27 pi=13` 8-byte drain. PEER markers still fire. Wineserver holds both ends of a connect/accept pair; plain write (reply-sized) is consumed by receive_fd.

## Proposals
1. **Architect** — Tag unix origin (pair/connect/accept); only treat connect+accept same-table PEER as leak/poison.
2. **Sentinel** — Hard-drop client end on accept if present (r260a style). Rejected: caused Not a socket when tables shared.
3. **Scholar** — Match wine: reply on reply_fd pipe only; msg socket only SCM-bearing traffic for receive_fd.
4. **Engineer** — On read of connect/accept PEER with scmn==0: drain poison, return EAGAIN so receive_fd waits for real SCM.
5. **Pathfinder** — Ship Engineer drain + origin tags; if still stuck, audit fdtab_switch so ends never co-reside.

## Vote
Majority: Architect + Engineer + Pathfinder + Scholar. **Origin tags + poison drain on PEER self-talk without SCM.**
