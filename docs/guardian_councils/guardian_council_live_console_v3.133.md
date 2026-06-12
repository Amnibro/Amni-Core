# Guardian Council — v3.133.0: the live streaming console (cow2 multi-yield + pipe bug CRACKED)

Question: find and fix the root cause of the cow2 multi-yield + pipe bug; land the true live console.

## Architect
A pipe wpos/rpos serial trace (added temporarily to efi_sys_write/read) was decisive: write #1 = `n3 w03` (correct, "a0\n"), but write #2 = `n6 w09` — the child's syscall LENGTH argument is 6, not 3, after a yield. Cause: the LSTAR handler saves/restores the guest's arg registers (rdi/rsi/rdx/r10/r8/r9) via the GLOBALS g_lx_a0..a5. In the cooperative cow2 model, the parent runs syscalls between the child's yields and overwrites those globals; on resume the LSTAR exit restores the child's rdx from the PARENT's stale value. The Linux ABI requires the kernel to preserve rdi/rsi/rdx/r10/r8/r9 across a syscall — so this is a real kernel bug. Vote: save/restore the guest arg registers PER-TASK in lx_park.

## Sentinel
The fix is localized to lx_park (the cooperative park) + the pend struct: add s_a0..s_a5/s_nr fields; save g_lx_a0..a5/g_lx_nr at park (alongside s_rip/s_rsp/s_flg); restore them on resume. No change to the fork first-start path, no change to LSTAR, no change to the vfork/clone/cow paths. The diagnostic pipe trace was REVERTED (efi_syscalls.c restored from backup) before the fix. Risk: it touches the cooperative scheduler -> verify ALL concurrent-fork probes (qforkcow3/3b/3exec/3fb/3win) + node + boot. Vote: SAFE if every concurrent-fork probe stays green (they did).

## Scholar
Verify the fix at the syscall layer AND end-to-end. (a) wmpt (cow2, child writes 3 lines to a pipe across yields): before fix R0=3,R1=6,R2=6; after fix R0=3,R1=3,R2=3. (b) wmstream (cow2, child streams 6 lines via a pipe across yields, parent renders each into a console window): got=6, rows=6 -> all 6 lines render. The screenshot shows ln0 a..ln5 f. Vote: syscall-len + end-to-end pixel proof.

## Engineer
lx_park: + g_lx_pend[idx].s_a0..s_a5/s_nr = g_lx_a0..a5/g_lx_nr at park; restore on resume. wmstream.c (cow2): present a console; fork; child unrolled-writes ln0..ln5 to a pipe with a yield between each; parent yields+reads each + AMNI_WM_WRITE into the console; assert got==6 && rows==6 && reaped status 7 -> wmstream-17. Vote: ship.

## Pathfinder
This unlocks the TRUE live incremental console — a window showing a program's output as it is produced across processes — which was blocked for ~5 iterations (v3.128-v3.132) and is the surface Claude Code's output lands on. It also fixes ANY cooperative cow2 producer that does multiple syscalls across yields (the loop chaos was the same arg-register corruption). A real keystone. Vote: ship; this is the multi-process terminal foundation.

## Verdict
UNANIMOUS: fix the cow2 multi-yield arg-register corruption by saving/restoring the guest arg registers PER-TASK in lx_park (Linux ABI compliance) — localized, gated, every concurrent-fork probe re-verified green. Ship wmstream-17 (live 6-line streaming console, got=6 rows=6) + a screenshot. Verify no regression across boot/node/claude/TLS/concurrent-fork/WM(all)/dup + qreg + suite.
