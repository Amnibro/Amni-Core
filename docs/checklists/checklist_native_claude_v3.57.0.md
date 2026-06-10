# Checklist — v3.57.0: ripgrep recursive search + 2 real kernel fixes

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.57.md)
- [x] Backups → backups/{fetch_node.sh,linuxabi.c,efi_syscalls.c}.v3.57.0.bak
- [x] Stage /rgtree dir tree (a/, b/sub/, NEEDLE in a1 + deep) via fetch_node.sh
- [x] CAPABILITY: ripgrep recursive search VERIFIED (qrg.ps1) → /rgtree/a/a1.txt:NEEDLE + /rgtree/b/sub/deep.txt:NEEDLE, exit 0, ENOSYS none (correct nested path:line, skips non-matches; no new syscall — existing getdents64+open/stat+rayon scheduler suffices)
- [x] KERNEL FIX 1: removed stale `.so→g_trc=1` debug trigger in efi_sys_open (per-syscall serial flood after any .so load; slowed/truncated runs; kernel 706560→695296)
- [x] KERNEL FIX 2: scheduler thread-pool reset (g_lx_pend/clone_cur/cur_idx/rr) in amni_linux_run/exec → process isolation (no resuming a prior program's dead threads)
- [x] Probed apply-seccomp: needs real namespaces (unshare 272), outside single-process model → scoped out; dup(32)/rseq(334) deferred
- [x] DIAGNOSED: rg recursive slow AFTER node in qreg = node's unreclaimed heap (no per-process page reclaim) → rg allocs + MADV memsets crawl under TCG. Recursive kept in qrg.ps1 (reliable); per-process memory reclaim scoped as next rung
- [x] qreg keeps rg version + single-file search (reliable); trace gate reverted; qrgdbg temp removed
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending)
- [x] changelog + node_plan + arch-map + version 3.57
- [ ] commit + push origin master
- [ ] ScheduleWakeup next
