# Guardian Council — v3.82.0: pgexec — a REAL compiled program runs under forked child CR3s (3-process table + multi-child reap)

v3.81 ran an 8-byte hand-assembled stub through the process table. Next: (a) run a REAL toolchain-compiled C function (loop-bearing) as the process body — bridging from the stub toward a full ELF — and (b) scale the table to N processes (parent + 2 children, each its own CR3, both reaped by ppid). The fork machinery a real multi-process app needs.

## Architect
Refactor dup via a shared `dup_into(pml4,pdpt,pd,vbase,pp,cp)` helper (copy + cow_build into ANY page-table set); `amni_sub_dup_window` stays the public g_win3 wrapper; add a `g_win4_*` 4th set so 3 CR3s coexist (parent g_win2, child2 g_win3, child3 g_win4). Add a real compiled body `amni_sub_forkkid(int*)` (loop adds 45 per call — no globals/rodata → position-independent → relocatable). `amni_sub_exec_probe(vaddr,pp,cp,cp2,...)`: copy forkkid's .text bytes to pp+0; direct-call once to validate the source compiled correctly; G=200 at pp+0x100000; build parent CR3; dup_into child2 (cp) + child3 (cp2) (snapshot G=200); a 3-entry process table {pid1 parent ×1, pid2 child ×2, pid3 child ×3} run by the round-robin CR3-switching scheduler to ZOMBIE (exits 245/290/335); wait4 reaps BOTH children by ppid (290/335). The final exit-code assertion self-validates the relocated copies (broken copy → wrong exit → honest failure, never a false pass).

## Sentinel
SAFEST: a gated `pgexec` shell cmd (like pgproc), NOT in autorun/boot, NOT in any program/fork path, NOT touching syscall 57. cli around the whole schedule+reap; firmware CR3 restored; caller+stack identity-mapped under all 3 window CR3s (call/ret/stack work — pgproc proves it); the body runs only while a window CR3 is live. forkkid is a leaf (no buffers → no stack canary; no globals → no RIP-relative) so relocation is safe; we only execute from its entry to its ret (copied trailing bytes never run). The direct-call + exit-code asserts mean a bad copy fails loudly, never fakes success. NO syscalls in the body (a syscall-using ELF under a child CR3 IS the live fork(57) integration — scoped next). Verify boot_smoke + qreg.

## Scholar
This is the honest bridge: stub → real compiled program. forkkid is emitted by the C toolchain (a loop, not hand-bytes), copied and run at a relocated vaddr under a dup'd address space — exactly what fork+exec does, minus syscalls. Scaling to 3 processes with two children reaped by ppid hardens the exact bookkeeping a browser/compositor needs (many forked children). HONEST: still not an ELF-from-disk with syscalls — that's the live syscall-57 step.

## Engineer
1. ksubstrate.c: g_win4_* + dup_into + refactor amni_sub_dup_window + amni_sub_forkkid + amni_sub_exec_probe (reuse g_proc table + cow_build). 2. ksubstrate.h decl for amni_sub_exec_probe. 3. efi_main.c gated `pgexec` cmd (efi_alloc 0xA00000 → 3× 2MiB windows, call probe, print exits + reaped + pgexec-ok-17). 4. qpgexec.ps1 runner + add pgexec to qreg. VERIFY pgexec-ok-17 + boot_smoke + qreg (pgproc/pgsched/pgfork still green).

## Pathfinder
Real-compiled-program-under-forked-CR3 + N-process scheduling = the last gated step before live fork(57). NEXT (node_plan): wire syscall 57 — on fork, dup_into the CALLING process's program image + add a g_lx_proc entry + the linux scheduler swaps CR3 per process + wait4 reap; first child runs a syscall-free divergent computation (forkcow.c), then a child that execs /exectest at 0x200000 (forkexec.c). Keep the vfork fast-path. HONEST: real program under forked CR3 + N-way table verified; syscall-using ELF under a child CR3 (live syscall 57) next.

## Verdict
MAJORITY: implement dup_into + g_win4 + amni_sub_forkkid (real compiled body) + amni_sub_exec_probe (3-process table, real program per process, multi-child wait4 reap) and a gated `pgexec` cmd (Architect/Engineer/Scholar), self-validating copies + fully isolated from the linux fork path + firmware-CR3-restored (Sentinel), with live syscall-57 integration scoped next (Pathfinder). HONEST: real compiled program under forked CR3s + N-way table in a gated probe; syscall-using ELF-from-disk next.
