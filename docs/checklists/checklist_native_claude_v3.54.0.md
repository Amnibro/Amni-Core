# Checklist — v3.54.0: Bun module-graph frontier — kernel ruled out (diagnosis + JIT A/B)

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.54.md)
- [x] Backups → backups/{efi_syscalls.c,linuxabi.c}.v3.54.0.bak
- [x] Self-exe access diagnostic (SXOPEN/SXSEEK/SXRD/SXMMAP) + broad [OP] open trace + [RL] readlink trace
- [x] FINDING: Bun NEVER opens /proc/self/exe nor argv[0], NEVER readlinks — only cgroup/statm/urandom/`/` opens
- [x] FINDING: Bun reads its module graph from MAPPED MEMORY (graph in PT_LOAD; file tail is just the ELF section-header table, no appended-trailer magic)
- [x] FINDING: corrupt entry specifier = RUNTIME-GENERATED uniform 105×0x3f (no such run in the binary; terminal outputs raw, no '?' substitution)
- [x] A/B: JIT-OFF (LLInt) reaches module resolution → 0x3f specifier; JIT-ON → CPU-bound silence (TCG self-modifying-code storm) before any module output
- [x] CONCLUSION: kernel fully sufficient (ENOSYS none, segments mapped, syscalls faithful); blocker is JSC-on-QEMU-TCG → real-silicon (USB) path
- [x] WHPX hardware-accel probe (escape TCG): FAILS — OVMF faults in PlatformPei under whpx (both -cpu max + -cpu host); QEMU testing is TCG-bound
- [x] Strip ALL diagnostics (restored clean source from v3.54.0 backups); BUN_JSC_useJIT=0 kept as verified default
- [x] No regression: source byte-identical to committed v3.53 (verified suite 5399/0 + boot_smoke + qreg still hold)
- [x] changelog + node_plan + arch-map + version 3.54
- [ ] commit + push origin master
- [ ] ScheduleWakeup v3.55 (real-silicon/USB validation + tiny Bun-standalone reproducer)
