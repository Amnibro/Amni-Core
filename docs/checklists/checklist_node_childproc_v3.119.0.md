# Checklist — v3.119.0: dup2/dup/dup3 -> node child_process spawns + execs a real program (Electron path)

- [x] Scan: node child_process is the Electron multi-process engine; thello3.js (existing execFileSync probe, console.log = lost output)
- [x] thello_spawn.js (spawnSync probe, fs.writeSync) via fetch_node.sh + qspawn.ps1 single-probe
- [x] DIAGNOSE: node spawnSync HANGS after sp-start (silent). Added targeted spawn-trace markers (fork F / pipe p / wait4 W / execve E unconditional / ENOSYS !nr) -> traced: !1a9(io_uring) pp(pipes) F(fork) p(pipe) !21 = dup2(33) ENOSYS -> HANG
- [x] Guardian council (docs/guardian_councils/guardian_council_node_childproc_v3.119.md)
- [x] Back up (backups/{efi_main.c,linuxabi.c,efi_syscalls.c,exec.h}.v3.119*.bak)
- [x] efi_syscalls.c: efi_sys_dup2 (copy fd entry onto target, close target first, bump pipe refcount) + efi_sys_dup (alloc fd + dup2) + forward-decl efi_sys_close + api wiring
- [x] exec.h: +sys_dup2 +sys_dup; linuxabi.c: dispatch case 32 (dup) / 33,292 (dup2,dup3)
- [x] RE-TRACE with dup2: pp F p E/bin/busybox -> amni-spawn-42 -> exited 0 (the exec'd program RAN via node child_process)
- [x] REVERTED all diagnostic markers (F/p/W removed; execve E back to systrace==1; ENOSYS !nr removed)
- [x] qspawn.ps1 checks amni-spawn-42 -> VERIFIED node-childproc-exec-ran=True (clean, no markers)
- [x] HONEST gap documented: busybox wrote to console (not captured into node's pipe) + node did NOT resume after spawn -- the exec'd DYNAMIC program replaces node's image under vfork-collapse (no isolation). Full spawnSync (output capture + parent resume) needs NODE-CONTEXT FORK ISOLATION (node is 52MB ET_DYN; 2MiB cow2 window doesn't fit) = next frontier
- [x] NO regression: node True/True, serial forkexec4 True, claude --version 2.1.112, boot_smoke PASS
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.118.0 -> 3.119.0
- [x] commit (NO coauthor trailer) + push origin/master
