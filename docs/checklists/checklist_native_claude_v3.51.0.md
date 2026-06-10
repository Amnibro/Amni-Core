# Checklist — v3.51.0: crack the JSC-JIT #UD at RIP 0x1200004C

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.51.md)
- [x] Backups → backups/{efi_syscalls.c,linuxabi.c,efi_main.c}.v3.51.0.bak
- [x] Passive JIT-pool trace: linuxabi case 9 (mmap, prot&PROT_EXEC → `[MM a/len/prot/fl/ret]`) + case 10 (mprotect, prot&PROT_EXEC → `[MP a/len/prot b=<24 bytes>]`), gated mode-2 + capped 48
- [x] Run claude -cpu max (full drain) → trace: `[MM a=0 len=4002000 prot=7 fl=4022 ret=da69000]` then #UD. SINGLE RWX mmap (prot=7), NOT a W^X dual-map.
- [x] VERDICT: **NEITHER (a/b/c) — it's a JIT-POOL BASE-ALIGNMENT bug.** JSC's exec pool (128MB reservation, RBX=0x08000000) got mmap'd at the unaligned 0xDA69000; JSC aligns the pool base UP to a 64MB boundary (0xDA69000→0x10000000) but does NOT over-allocate for the alignment, so code at aligned_base+offset = 0x1200004C runs PAST the real 64MB mapping end (0x11A6B000) into identity-mapped firmware garbage → invalid opcode. Our efi_sys_mmap (AllocateAnyPages) only page-aligns.
- [x] FIX: efi_sys_mmap returns a power-of-2-aligned base for large maps (len>=4MB → align to pow2<=len capped 64MB; over-allocate by align, return aligned sub-region, free the slack). Haswell run NOT needed (cause is alignment, not TCG).
- [x] VERIFIED: aligned JIT pool now at 0x48000000 (64MB-aligned), **#UD GONE**, claude executes JSC-JIT'd code (multiple runs). Bundled sched_getaffinity/setaffinity/getcpu → 1 CPU.
- [x] FRONTIER (scoped v3.52): post-JIT claude goes CPU-bound (0 syscalls/380s, no crash, no version) — likely Bun parsing its appended standalone bundle (segment-only loader doesn't map it; readlink /proc/self/exe=-22). 1-CPU affinity did NOT change it.
- [x] Strip diagnostic scaffolding (inline trace, mmap/mprotect trace, open-genesis); kept heartbeat; rebuilt clean (no warnings)
- [x] No regression: suite **5399/0**, boot_smoke **PASS**, qreg (exectest/node/busybox/dynhello)
- [x] changelog + node_plan + arch-map + memory (v3.51.0)
- [x] claude clean-build #UD-gone confirmation (0 exceptions, executes JSC JIT) + USB D: refreshed + commit 56d2e52 + pushed origin/master (a995feb..56d2e52)
