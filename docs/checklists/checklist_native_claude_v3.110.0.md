# Checklist — v3.110.0: file-based env passthrough (/etc/amni_env) -> the real Claude CLI can receive ANTHROPIC_API_KEY (un-baked)

- [x] Scan node_plan.md + reproduce v3.109 frontier (`-p hi` loads config, advances to auth/network)
- [x] Probe: `node /claude/cli.js -p hi` (no net) -> runs SILENTLY past config (no config error, no exit) -> blocks post-config
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.110.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_syscalls.c,exec.h,fetch_node.sh}.v3.110.bak)
- [x] efi_syscalls.c: efi_load_env (reads /etc/amni_env via amni_efi_file_read+efi_path_wide, parses KEY=VAL into static g_envbuf, returns count) + api->load_env wiring
- [x] exec.h: +load_env api field
- [x] linuxabi.c: amni_linux_run + amni_linux_exec append load_env() results to envp (envp[16]->[24], en<23 guard)
- [x] fetch_node.sh: stage /etc/amni_env (dummy template AMNIENV + ANTHROPIC_API_KEY=sk-amni-dummy-17) + thello7.js probe (reads process.env via fs.writeSync)
- [x] qenvtest.ps1 (port 55640) + qclaudenet.ps1 (port 55641, e1000+dhcp claude run)
- [x] Build clean (only pre-existing warnings; BOOTX64.EFI rebuilt) + fetch_node staged env+probe
- [x] VERIFIED env passthrough: qenvtest -> amni-env:envpass17:key=sk-amni-dum (node read BOTH vars from /etc/amni_env), exit 0
- [x] MAPPED next frontier: networked `-p hi` (e1000+dhcp + key) still runs SILENTLY past config -> blocks in auth/network (no error/exit/ENOSYS) -> next = syscall-trace the run to find the stall (connect/recv/futex/epoll/stdin)
- [x] NO regression: boot_smoke PASS; claude --version still 2.1.112 + exit 0 (with env active); node green (qenvtest exit 0)
- [x] full qreg ALL-REG-PASS (no False, node-timing check green this run too)
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.109.0 -> 3.110.0
- [x] commit (NO coauthor trailer) + push origin/master
