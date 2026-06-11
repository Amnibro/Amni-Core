# Guardian Council — v3.119.0: dup2/dup/dup3 → node's child_process spawns + execs a real program (the Electron path)

Question: the real destination is browser/Claude-Desktop/Steam (all Electron/multi-process). Map what node's child_process.spawn needs vs the OS, and clear what we can.

## Architect
Traced node's `spawnSync("/bin/busybox",["echo","amni-spawn-42"])` (a sync spawn — no event-loop interleave). With targeted spawn markers (fork/pipe/execve/wait4/ENOSYS) the sequence after the script's `sp-start` was: `!1a9` (io_uring 425 ENOSYS — benign fallback) → `p p` (two stdio pipes) → `F` (fork 57) → `p` (pipe) → **`!21` = dup2 (33) ENOSYS → then HANG.** So node's spawn child calls `dup2` to wire its stdout to the capture pipe, and dup2 being unimplemented stalled the whole thing. Implemented `dup2`(33)/`dup`(32)/`dup3`(292): `efi_sys_dup2` copies the source fd-table entry onto the target (closing it first, bumping the pipe refcount); `efi_sys_dup` allocates a fresh fd then dup2s. New `g_lx_api->sys_dup2`/`sys_dup` + dispatch cases.

## Sentinel
The dup syscalls are additive (32/33/292 were ENOSYS → -38 before; nothing relied on that). The fd-entry copy shares the underlying object (pipe/file) and bumps the pipe refcount so close() accounting stays correct. The diagnostic spawn-trace markers were TEMPORARY (added unconditional-on-serial to read the trace, then fully reverted; execve's 'E' restored to systrace==1). VERIFY node + boot + serial forkexec + claude + the concurrent-fork + WM probes stay green.

## Scholar
With dup2 in, the trace became: `p p F p E/bin/busybox` → **`amni-spawn-42`** → `exited code 0`. node's child_process now forks, dup2s the pipes, and **execve's busybox, which RUNS and prints `amni-spawn-42`** — a real program executed via node's child_process. VERIFIED `qspawn` → node-childproc-exec-ran=True. HONEST remaining gap: busybox wrote to the console (not captured into node's pipe → r.stdout empty) and node did NOT resume after the spawn (no wait4, no `sp-rc=` line) — because the exec'd DYNAMIC program (busybox via ld-musl, loaded identity) REPLACES node's image under the vfork-collapse model rather than running isolated. Full spawnSync (output capture + parent resume) needs NODE-CONTEXT FORK ISOLATION — node is a 52 MB ET_DYN; the 2 MiB-window cow2 dual-window approach doesn't fit, so this is a real next-frontier (a larger-window or shadow-process copy of node's address space).

## Engineer
efi_syscalls.c: efi_sys_dup2 + efi_sys_dup (+ forward-decl of efi_sys_close) + api wiring. exec.h: +sys_dup2/+sys_dup. linuxabi.c: dispatch cases 32 (dup) / 33,292 (dup2,dup3). fetch_node.sh: thello_spawn.js (spawnSync probe, fs.writeSync). qspawn.ps1 (single-probe, checks amni-spawn-42). Diagnostic markers added + fully reverted.

## Pathfinder
This is the first real crack in the Electron door: node's child_process — the multi-process engine Electron/Claude-Desktop are built on — now forks and EXECUTES a real program via the OS's fork+dup2+execve. dup2 is a genuinely missing primitive many programs need. The precise next frontier is mapped: a forked node child must run isolated (its own address-space copy) so node survives + captures the child's output. That's the rung toward Electron actually running.

## Decision
UNANIMOUS: ship dup2/dup/dup3 + the node-child_process finding. VERIFIED `qspawn` node-childproc-exec-ran=True (busybox ran via node's child_process: pipes→fork→dup2→execve→`amni-spawn-42`). NO regression: node True/True, serial forkexec4 True, claude 2.1.112, boot PASS, qreg ALL-REG-PASS. Honest gap (output-capture + parent-resume = node-context fork isolation) documented as the next frontier. Shipped v3.119.0.
