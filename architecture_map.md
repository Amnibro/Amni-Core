# Amni-Core Architecture Map
## Frontier 2026-07-22 r331
- Early terminate path dead (r330)
- ProcessParameters ImagePathName filled (r331)
- Wall: post-NLS #UD (ntdll deliberate trap) -> SPAWN-KILL
## Memory
- Params written into existing PEB-linked regions only
## Next r332
- Post-NLS #UD root: what status path after NLS-KEEP; soft-ret vs real continue past Ldr
