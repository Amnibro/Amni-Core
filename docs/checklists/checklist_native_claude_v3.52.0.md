# Checklist — v3.52.0: serve /proc/self/exe (Bun's standalone bundle self-read)

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.52.md)
- [x] Backups → backups/{efi_main.c,efi_syscalls.c,linuxabi.c,efi_syscalls.h}.v3.52.0.bak
- [x] ctx struct: self_exe_data/self_exe_size/self_exe_path (efi_syscalls.h) + amni_linux_set_self_path (linuxabi.h)
- [x] efi_main: set ctx self_exe_data=ld/size=lsz/path=largv[0] + amni_linux_set_self_path(largv[0])
- [x] efi_sys_open: early match /proc/self/exe + the program's own path → FK_FILE backed by self_exe buffer (read-only, mmaped=0); close guarded to never free the shared buffer
- [x] linuxabi readlink(89)+readlinkat(267): /proc/self/exe → g_lx_self_path (general, from largv[0]) + len; else -EINVAL
- [x] programs/selfexe.c (raw-syscall ET_EXEC: readlink+open+read ELF magic) + build.sh + build_all staging + qreg
- [x] VERIFIED: linux /selfexe → readlink=/selfexe, open+read=ELF magic → **selfexe-ok-17**, exit 0, ENOSYS none
- [x] claude run with /proc/self/exe served: NO change (Bun never opens /proc/self/exe before stall) → bundle hypothesis DISPROVEN. BUN_JSC_useJIT=0 (diagnostic, reverted) → JIT pool mmap gone, silence → #PF at RIP 0x07FFFFFF CR2=0x..AFAFAF (LLInt poison). JIT-on=TCG-SMC loop, JIT-off=LLInt #PF. Scoped v3.53.
- [x] Strip diagnostic scaffolding (inline trace, [OPEN] genesis); kept heartbeat; rebuilt clean (no warnings)
- [x] No regression: suite **5399/0**, boot_smoke **PASS**, qreg (exectest/selfexe/node/busybox/dynhello) — running
- [x] changelog + node_plan + arch-map + memory (v3.52.0)
- [ ] USB + commit + push origin/master
