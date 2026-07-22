# Guardian Council — r291 ARCH_SET_GS

## Problem
Post-WAKESEL #PF RSP=0 @ 0x8b2699e6. TEB stack valid. Wine `call_init_thunk` does `arch_prctl(ARCH_SET_GS, teb)` then `ARCH_GET_FS` — case 158 only handled SET_FS (0x1002); SET_GS/GET_FS were silent no-ops returning 0.

## Votes
| Guardian | Proposal | Vote |
|----------|----------|------|
| Architect | Implement full arch_prctl GS/FS get/set + sticky GS MSR | YES |
| Sentinel | Minimal SET_GS only, leave GET_FS | NO (GET_FS leaves pthread_teb garbage) |
| Scholar | Match Linux: 0x1001 SET_GS, 0x1003 GET_FS, 0x1004 GET_GS via MSRs | YES |
| Engineer | wrmsr 0xC0000101 + re-apply after dispatch like FS | YES |
| Pathfinder | Also fix stack mapping first | DEFER (stack range already mapped 2MB) |

**Majority: implement ARCH_SET_GS + GET_FS + GET_GS + sticky GS reapply.**
