# Guardian Council — v3.120.0: dup2 stdout->pipe redirect works; node-context fork isolation diagnosed (the deep frontier)

Question (the spawnSync unlock): make node's vfork+exec preserve node + the dup2'd pipe so spawnSync captures output + resumes.

## Architect
Investigated the two v3.119 gaps precisely: (1) `efi_sys_write` gated the fd-table dispatch on `fd >= 3`, so a `dup2`'d fd 1 (stdout) was IGNORED -> writes went to the console, not the pipe; (2) `amni_linux_exec` on entry does `g_lx_vfork_pending=0` + `amni_linux_proc_reset()` -> a vfork-child exec clears the parent-restore state, so node is never resumed on the child's exit. The attempted full fix: (a) `efi_sys_write` honor a dup2'd fd 1/2 (`fd>=1`); (b) gate the exec-reset on `!g_lx_vfork_pending`; (c) snapshot/restore the fd table across the vfork child (so node's fds survive the child's dup2/close).

## Sentinel (the crash finding)
(b)+(c) CRASHED ("Can't find image information" + a fault dump): running the exec'd busybox in node's SHARED address space while node's libuv clone-threads are still registered in g_lx_pend (the exec-reset was skipped) faults on the parent restore. This CONFIRMS the deep frontier: node-context fork can NOT use the vfork-share model (busybox sharing node's space + node's thread/scheduler state) — it needs REAL isolation (a child address-space copy + its own fd table), which the 2 MiB cow2 window doesn't fit for node's 52 MB ET_DYN. Per the bootability rule, (b)+(c) were fully REVERTED.

## Scholar (the salvaged real capability)
Kept ONLY (a), the correct + safe part: `efi_sys_write` now honors a `dup2`'d fd 1/2. VERIFIED standalone (no node) via `dupwrite`: a program does `pipe` -> `dup2(pipe_w, 1)` -> `write(1, "dupwrite-17")` -> the write lands in the PIPE (NOT the console) -> `read(pipe_r)` captures it -> `dupwrite-ok-17 stdout-redirected-to-pipe` + exit 0. The test message did NOT leak to the console (proof the redirect worked). NOTE: this correctly changes node's spawn behavior — busybox's stdout now goes into node's capture pipe (off the console), so the v3.119 "amni-spawn-42 on console" side-effect (which only happened because the redirect was BROKEN) is gone; node still can't read the pipe (it doesn't resume — the fork-isolation gap above). qspawn is now a diagnostic of that open frontier, not a pass marker.

## Engineer
efi_syscalls.c: efi_sys_write `fd>=3`->`fd>=1` (honor dup2'd stdout/stderr). dupwrite.c (pipe+dup2(pw,1)+write(1)+read(pr)+verify) + build.sh + build_all.sh staging + qdupwrite.ps1. The vfork-share-exec attempt (exec-reset gating + fd snapshot/restore) was reverted to the v3.119 backups.

## Pathfinder
A real correctness rung: programs can now redirect stdout/stderr through dup2 (the basis of shell pipelines + fork+exec stdio capture). And the node-spawn frontier is now sharply defined: the missing piece is REAL fork isolation for node — a child that gets a copy of node's address space + fd table, runs the exec'd helper isolated, and lets node resume + read the pipe. That (a COW copy of an arbitrary-size process, or a shadow-node) is the concrete next design.

## Decision
UNANIMOUS: ship the dup2 stdout/stderr redirect + the node-fork-isolation diagnostic. VERIFIED `dupwrite-ok-17 stdout-redirected-to-pipe` + exit 0 (dup2 redirect works, output captured into a pipe). The vfork-share-exec attempt crashed -> reverted (bootability protected); finding documented: node-context fork needs real isolation. NO regression: node True/True, forkexec4 True, claude 2.1.112, boot PASS, qreg ALL-REG-PASS. Shipped v3.120.0.
