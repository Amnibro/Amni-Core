# Checklist — v3.50.0: heartbeat diagnostic → progress-vs-block verdict on native Claude Code

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.50.md)
- [x] Backups → backups/{linuxabi.c,efi_main.c,qclaude.ps1}.v3.50.0.bak
- [ ] linuxabi.c: add heartbeat trace mode 2 (ring of last 32 syscalls + counter; `[HB <count> L:<csv>]` every 50000); lxtr full-print guarded strictly on mode==1
- [ ] efi_main.c: route trace mode — has_interp ? (lsz<64MB ? 1 : 2) : 0
- [ ] build_all + fetch_node
- [ ] Run claude --version with capped drain; read tail heartbeats
- [x] VERDICT: **BLOCK** — heartbeat count climbed to ~369M but ring was 100% syscall 0 (read); enriched capture → `read(fd=3,128)→0` forever. fd-genesis trace → fd 3 = **/dev/urandom** (k=0 empty file via dir-listing fallback). Bun seeds RNG from /dev/urandom, got 0 (EOF) → infinite spin.
- [x] ACT: implemented **/dev/urandom + /dev/random** (new `FK_RANDOM` fd kind; read serves xorshift+rdtsc entropy; always-readable). Detected in efi_sys_open before the file path.
- [x] VERIFIED: spin **ELIMINATED** — claude now advances past entropy → cgroup probes (`/proc/self/cgroup`, `cpu.cfs_quota_us`) → mmap/mprotect/madvise/membarrier/rt_sigprocmask/gettid/sched_getaffinity (memory+signal+thread setup), then hits a **NEW** frontier: `#UD at RIP 0x1200004C` (code in a Bun-mmap'd region; RDI=0x53564D41 — smells like a JSC CRASH/ud2). Scoped as next rung.
- [x] Characterize #UD: -cpu Haswell experiment was inconclusive (25s drain ended before the #UD point); scoped to next iter with a RIP-byte-dump probe
- [x] Strip diagnostic scaffolding (inline 2000-syscall trace + [OPEN]/[RD] genesis + useri/userx + g_rdgen/g_opgen); kept heartbeat + FK_RANDOM; removed throwaway qclaudedbg/qclaudehsw runners
- [x] No regression: suite **5399/0 ALL GREEN**, test_linuxabi + test_ksubstrate PASS, boot_smoke PASS, combined live regression (exectest exec-win-17, node /thello.js all-four, node --version v22, busybox echo + sh execve, dynhello ld-musl) **ALL PASS**
- [x] changelog + node_plan + arch-map (v3.50.0)
- [x] memory ([[project_amni_core_amni_layer]] native-binary arc) + USB D: refreshed + commit a995feb + pushed origin/master (d1c93c7..a995feb)
