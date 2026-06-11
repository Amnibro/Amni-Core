# Guardian Council — v3.99.0: fork+exec launcher runs NODE (the Claude Code runtime)

Question: prove the serial fork+exec launcher can run NODE — the Node.js runtime that Claude Code itself runs on — in the cow: child. node is a 52 MB ET_DYN ld-musl binary with threads, an event loop, and heavy syscall use. If a forked child can execve node, run a JS program (fs + timers), and the parent can reap it, that is a giant step toward Claude-on-the-OS as an isolated process.

## Architect
node is ET_DYN (PIE) + PT_INTERP /lib/ld-musl — the exact class v3.97 enabled and v3.98 (busybox) confirmed scales. node loads via efi_alloc=identity, runs under the child CR3 g_win3 (identity except the 0x200000 window). node's clone threads register as g_lx_pend entries with cr3==0 (no CR3 switch) so they run under the current CR3 = g_win3 = node's address space — correct. So NO new kernel mechanism: this is the capability demo scaled to the heaviest real binary yet. VERDICT: a test program only — forkexec5.c execve("/usr/bin/node", {"node","/thello.js"}).

## Sentinel
ZERO kernel change (linuxabi.c / efi_main.c untouched) -> zero regression risk; the EFI binary is behaviorally identical to v3.98. node is HUGE + cold-compiles slowly on TCG -> the single-probe needs a big drain (80 s); per the standing memory note, cold-compile slowness is NOT a bug. Because node-exec is so slow, do NOT add it to qreg (qreg already runs node once via the direct path; a second cold node run would bloat it) — keep forkexec5 single-probe-only; the dynamic-exec path stays regression-guarded by forkexec3/4 in qreg. Verify boot_smoke + direct node + qreg unchanged.

## Scholar
thello.js exercises real node: fs.writeSync (amni-sync:17), fs.writeFileSync+readFileSync roundtrip (amni-fs:fs-roundtrip-17), console.log (amni-node-js:17), setTimeout (amni-timer:17 = the event loop drained a timer). All four printing under the cow child proves node truly ran, not just loaded. node probes io_uring_setup (425) and gracefully falls back (ENOSYS 425 logged, node still exits 0) — benign, same fallback node uses on any kernel without io_uring. env (BUN_JSC_useJIT=0 etc.) comes from cow_exec_jump's static env[], sufficient.

## Engineer
Surface: programs/forkexec5.c + build.sh + build_all staging + qforkexec5.ps1 (port 55624, 80 s drain). No .c kernel edits. argv {"node","/thello.js"} via v3.96 passthrough; dynamic load via v3.97.

## Pathfinder
This is the north-star-adjacent milestone: NODE — the literal runtime Claude Code executes on — running as an isolated forked child process, with a working event loop and filesystem, then reaped. The launcher is proven against the exact runtime the GUI/Claude goal needs. The remaining gap to Claude-on-the-OS is breadth (more syscalls / io_uring / a real entry script), not the launch mechanism.

## Decision
UNANIMOUS: demo on the v3.97/3.98 path with forkexec5.c (no kernel change), single-probe only (too slow for qreg). VERIFIED `linux cow:/forkexec5` → amni-sync:17 + amni-fs:fs-roundtrip-17 + amni-node-js:17 + amni-timer:17 (node ran a full JS program with fs + event loop in the COW child) + forkexec5-prog-17 launched (parent reaped), exit 0 (one benign ENOSYS 425 io_uring, node fell back). kernel unchanged, boot_smoke PASS, direct node + qreg green. Shipped v3.99.0.
