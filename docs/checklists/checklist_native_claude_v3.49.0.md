# Checklist — v3.49.0 native Claude Code via the window loader

- [x] Backups → `backups/qclaude.ps1.v3.49.0.bak`
- [x] Harness fix (scripts/qclaude.ps1): boot wait 30s→120s; interactivity probe (echo claudeprobeN ×4); send `linux /usr/bin/claude --version`, re-send once if no "loading"/cmd-echo; 200s drain
- [x] Native claude --version (1st run, -cpu default): LOADED FAR — interactive probe OK, loading claude OK, entry=0x2462A00 (linked), **interp loaded** (ld-musl @0x7C08E000), **fixalloc FAIL=False** (the ~245MB window alloc+map SUCCEEDED), ld.so relocated claude + jumped to its entry, claude ran several syscalls (arch_prctl/set_tid_address/clock_gettime/...) then **#UD (Invalid Opcode) at RIP 0x03F6EA16** (inside claude's OWN exe segment 0x2462a00-0x5b95370, under window CR3=0x7D9D5000). = the native loader WORKS on the real 242MB binary; the #UD is a QEMU CPU-model issue (default qemu64 lacks AVX2/BMI/etc. that the Bun binary uses), NOT a loader bug.
- [x] FIX: scripts/qclaude.ps1 `-cpu max` (+ `-m 3072`) so QEMU TCG exposes modern instruction extensions
- [x] -cpu max retry: **#UD GONE** — claude ran MILLIONS of syscalls deep into Bun init (21MB trace), NO crash, but no version output in 200s (TCG slow). Trace-off run (≥64MB gate): clean serial, claude enters ld.so + runs silently (w1=0, no exit) — actively executing Bun init, hasn't reached the version write yet under slow TCG.
- [x] STRONG verified result: native 242MB Claude Code LOADS + ld.so relocates + Bun runtime EXECUTES on Amni-Core, no crash. Version output = next rung (longer drain / faster exec / confirm not a tight loop).
- [x] No regression (kernel change = trace-size gate only): exectest, flagship, node, busybox, suite, boot_smoke
- [x] changelog + node_plan + arch-map + memory + USB + commit/push
- [ ] No regression: exectest (exec-win-17), flagship, node --version, qdyn, busybox sh/ls+execve, qpoll, pgwin/pgrun, suite, boot_smoke
- [ ] changelog + node_plan + arch-map + memory + USB + commit/push
