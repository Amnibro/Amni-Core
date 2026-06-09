# Guardian Council — v3.38.0: NODE RUNS JS (cooperative thread scheduler; the wrong tree corrected)

## The review that cracked it (the maintainer asked: "are we barking up the wrong tree?")
Fresh-eyes audit of the v3.34 "clone=0 → Node is single-threaded → threading theory disproven" finding revealed **instrumentation blindness**: `amni_linux_syscall0` short-circuits `clone`(56) BEFORE `amni_linux_dispatch`, and the `lxtr` trace lives at the top of dispatch — so clone calls were structurally invisible to the serial trace. The "disproof" counted tokens that could not exist. v3.33's deferred-thread theory was right all along; v3.34/v3.35's "no-fd ref'd handle" hunt was chasing an artifact.

## Evidence chain (each step verified live)
1. Traced clone at its real interception point (`C<tid>`) + pending-count/RIP at the epoll block (`P<n>R<rip>`): **C<2> + P<1>** — a clone'd thread existed, parked, never run.
2. Started pumping pending threads from the epoll wait loop → discovered (via `q<0>f` then the block continuing in-thread) that the blocking `epoll_pwait(-1)` was **the worker's own private libuv loop** (Node's `DelayedTaskScheduler` runs `uv_run` forever on its own loop), not main's. Main was suspended in the platform constructor's `sem_wait` the whole time — which is why even an empty script blocked and `thello.js` was never opened.
3. Built the cooperative scheduler: park-on-futex-wait + park-on-epoll-block (poll→park→resume loops) + resume-parked via round-robin. First version starved fresh threads (parked-first scan always picked thread 0; threads 1–4 never started) → single fair scan accepting parked OR unstarted.
4. **`node /thello.js` → `amni-sync:17` + `amni-node-js:17` → exit 0.** Six threads scheduled (delayed-task scheduler + V8 platform workers). Node probed io_uring(425), got ENOSYS, fell back to epoll correctly.

## Guardians
- **Architect:** The cooperative scheduler is the faithful single-CPU realization of the Linux thread model: threads yield at blocking points (futex WAIT, epoll block), context saved per-thread (own stacks from clone → setjmp/longjmp safe), FS-base swapped per thread. No emulation; real native code on real stacks.
- **Sentinel:** muslthread (qdyn) exercises the rewritten clone/futex path — MUST verify. The `stat` exec-bits change (0x81ED) is intentional (PATH search; made the shell find applets) — test pin updated with meaning, not silenced. Worker positive-timeout epoll capped so it terminates. test_linuxabi mock sigs unchanged.
- **Scholar:** Node platform = 1 DelayedTaskScheduler (own uv loop) + 4 workers (cond_wait). uv threadpool spawns lazily → LX_NTH raised 8→16. Parking inside dispatch is safe: each thread's kernel C frames live on that thread's own stack; resume restores saved rip/rsp/flags/FS into the syscall-exit globals.
- **Engineer:** Diagnostics that cracked it stay (C/P/R/q/Y/Z markers, all g_trc/systrace-gated). The pump hook is a function pointer (amni_efi_syscalls_set_pump) — zero link dependency for host tests.
- **Pathfinder:** THE Node wall is down — V8 + libuv + real threads + event loop all work. Next: gettid(186)/statx(332) from the radar, then fs/net in Node, execve wiring for shell externals, then Claude Code itself.

## Verdict (5–0)
Ship the cooperative scheduler + diagnostics + exec-readiness syscalls (stat exec bits, faccessat; execve dispatch present, callback wiring scoped next). Lesson recorded: never trust a "syscall absent" conclusion without confirming the syscall passes the trace point.
