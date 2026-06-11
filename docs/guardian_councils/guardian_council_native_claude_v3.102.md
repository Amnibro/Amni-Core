# Guardian Council — v3.102.0: ENVP passthrough + fd/pipe capacity (toward node child_process)

Question: the iteration goal was node child_process.spawn (how Claude Code runs tools). Investigation surfaced TWO gaps: (1) EMFILE — node's spawn exhausts the tiny pipe pool; (2) a DEEPER one — node's libuv spawn expects the child to run CONCURRENTLY (node continues, reaps later via waitpid/SIGCHLD), which the serial vfork-COW path cannot do (the non-cow execve resets the vfork state). Decide what ships cleanly + safely this iter.

## Architect
The deep gap (concurrent spawn) is the SAME concurrent-fork dependency that is parked (forkcow3: #GP deep in the cooperative-scheduler-on-the-guest-stack). Closing it safely is not a one-iteration job and must not risk the default path. So: do NOT chase concurrent spawn now. The EMFILE limit, however, is real and trivially safe to lift (pure capacity). And a clean, COMPLETE adjacent capability — ENVP passthrough — lands fully. VERDICT: ship envp passthrough as the headline + keep the fd/pipe bump as prep; document the spawn blocker.

## Sentinel
Two kernel changes, both verified safe: (1) EFI_NPIPE 8->32 + EFI_NFD 64->128 (pure array-size capacity, no logic change — node provably hit the EMFILE; more headroom never hurts). (2) execve callback gains envp: typedef + setter + case 59 (reads g_lx_a2) + lx_execve_cb signature + cow_exec_jump gains xenv. The non-cow execve path is unchanged in behavior (envp merged only on the cow path). Re-verify boot + node + busybox-exec + static-exec + TLS + qreg. node spawn still crashes (the deep gap) but that is gated to an unshipped probe; the default build is green.

## Scholar
ENVP semantics: the exec'd program should receive the parent's environment. Like argv (v3.96), the envp strings live in the parent image that amni_elf_load overwrites, so lx_execve_cb snapshots envp into g_cowenvbuf BEFORE the load. cow_exec_jump MERGES: the runtime defaults (PATH, BUN_JSC_useJIT=0, ...) FIRST, then the parent's vars appended (envp[32], up to 31) — so node still gets its required env AND the app gets its custom vars. Proof: busybox `env` prints `AMNIV=cowenv17` (parent var) alongside the defaults.

## Engineer
Surface: efi_syscalls.c (2 defines); linuxabi.c (execve typedef/setter/case-59/cow_exec_jump + envp[32]); linuxabi.h (2 decls); efi_main.c (lx_execve_cb +envp snapshot + pass); programs/forkexec8.c (execve busybox env with AMNIV=cowenv17); qforkexec8.ps1 (port 55629) + added to qreg (fast, busybox-based).

## Pathfinder
Real apps (and Claude Code) read environment vars (config, tokens, locale). ENVP passthrough makes the launcher pass a real environment to the child — a necessary capability. The fd/pipe bump removes the FIRST blocker to node's tool-spawning; the SECOND (concurrent fork) is now precisely scoped as the next big target (and it is the same work that unlocks forkcow3). Honest framing: spawn is NOT done; its first gap is fixed and its remaining blocker is documented.

## Decision
UNANIMOUS: ship ENVP passthrough (verified: forkexec8 -> AMNIV=cowenv17 + forkexec8-prog-17 launched, exit 0, ENOSYS none) + the fd/pipe capacity bump (verified safe: boot + node + busybox-exec + static-exec green). Document node-spawn's concurrent-fork blocker in node_plan. boot_smoke PASS, qreg ALL-REG-PASS. Shipped v3.102.0.
