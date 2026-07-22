# Guardian Council r309 — post-MAP c000007b

Date: 2026-07-09

## Problem
r308b: three real PE maps (kernel32 SOI=0x63000, kernelbase 0x295000, ntdll 0xaa000) stick with MZ/PE and relocs. Immediately after: #UD stack `c000007b`. No R298-UNMAP. Serial shows `R307-MAP-SELF` then `R306-TS0` after each MAP.

## Approaches

### Architect
Map path calls `lx_peb_clear_ldr()` after every success — wipes modules Wine registers between MAP calls. kernel32 lands, list cleared before kernelbase; imports cannot resolve → STATUS_INVALID_IMAGE_FORMAT. **Remove clear_ldr + TS0 from post-MAP.** Keep null-Flink repair only.

### Sentinel
clear_ldr was anti-AMFS-spin armor. With soft AMFS (c00000d4) and real MZ maps, wiping is worse than spin. Gate: do not empty lists that contain DllBase with valid MZ. Prefer full removal first; re-add targeted unlink only if AMFS spin returns.

### Scholar
Wine `find_existing_module` / `build_module` need stable PEB.Ldr across sequential NtMapView. Fake LDR with `Initialized=1` may also skip Wine's own Ldr init — set `Initialized=0`. Prefer preferred ImageBase later; not blocking if low+reloc maps stick.

### Engineer
Minimal surgical patch in `linuxabi.c` MAP success path: delete `lx_peb_clear_ldr()` call and R306-TS0 stamp zero walk; emit `[R309-NOCLR]`. Backup v309. Rebuild EFI disk. QEMU 300s IDE.

### Pathfinder
If still c000007b after NOCLR: (1) force-backed preferred base (no unbacked high FIXED return), (2) seed LDR entries for mapped pem[], (3) apiset c0000482. Do not reintroduce false AMFS SUCCESS.

## Vote
Architect + Sentinel + Engineer + Scholar = remove clear_ldr/TS0, Initialized=0.
Pathfinder secondary track deferred.
**Majority: ship r309 NOCLR.**
