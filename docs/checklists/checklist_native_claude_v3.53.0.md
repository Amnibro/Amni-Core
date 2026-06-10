# Checklist — v3.53.0: native Claude Code's Bun runtime fully boots

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.53.md)
- [x] Backups → backups/{linuxabi.c,efi_syscalls.c}.v3.53.0.bak (efi_file.c pre-edit in git)
- [x] Window-mmap collision (#PF) FIXED: efi_sys_mmap allocates above the window CR3's non-identity range (vaddr==phys)
- [x] cgroup memory.limit/soft_limit/max served a real 2GiB value (GC heap sizing)
- [x] Large-mmap under window via guarded AllocateAnyPages (128MB → 0x50000000; was -12/#BP)
- [x] AnyPages-first for ALL sizes → 4KB-after-big succeeds (was -12/#BP)
- [x] Removed INVALID BUN_JSC_useGigacage env var (hard exit-1); kept valid BUN_JSC_useJIT=0 (TCG-SMC workaround, documented)
- [x] close_range(436), /proc/self/statm, sched_yield(24) implemented
- [x] amni_efi_file_read loops file->read (full 242MB; UEFI FAT short-read safety)
- [x] VERIFIED: claude allocates every arena → prints `Bun v1.3.14 (Linux x64 baseline)` → ENOSYS none (all syscalls served)
- [x] NEW FRONTIER scoped: Bun standalone embedded-module-graph entry resolves to a corrupt specifier (node_plan.md v3.54)
- [x] Strip ALL diagnostic scaffolding (inline trace, [OPEN]/[RD]/[MM] genesis, useri/userx/g_opgen/g_rdgen); heartbeat kept
- [x] case 9 reverted to plain dispatch
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (exectest/selfexe/node±version/busybox/dynhello)
- [x] changelog + node_plan + arch-map updated; version 3.53.0
- [x] Deleted temp scripts/qclaudelong.ps1
- [ ] commit + push origin/master
- [ ] ScheduleWakeup v3.54
