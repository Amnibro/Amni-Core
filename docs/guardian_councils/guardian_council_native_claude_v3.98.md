# Guardian Council — v3.98.0: fork+exec launcher runs BUSYBOX (the real-app milestone)

Question: prove the serial fork+exec launcher can run a REAL, large, multicall dynamic application — busybox — in the cow: child. busybox is an 808 KB ET_DYN ld-musl binary; if a forked child can execve it, run a command, and the parent can reap it, that's the template for launching a real shell / app as an isolated child process.

## Architect
busybox is ET_DYN (PIE) + PT_INTERP /lib/ld-musl — exactly the class v3.97 just enabled (PIE loads via efi_alloc=identity, runs under child CR3 g_win3, ld-musl loaded identity + AT_BASE set, real auxv passed). So NO new kernel mechanism is required: this rung is a capability DEMONSTRATION on the existing path, scaled up from a tiny dynhello to a real 808 KB multicall binary. VERDICT: a new test program only — forkexec4.c execve("/bin/busybox", {"busybox","echo","cowbb17",0}).

## Sentinel
ZERO kernel change (linuxabi.c / efi_main.c untouched) means zero regression risk to boot/node/clone — the EFI binary is behaviorally identical to v3.97. Still verify boot_smoke + node + the prior forkexec1-3 + qreg per discipline (the ESP changed because a program was added). busybox is bigger → give the probe generous drain (18 s) for ld-musl to relocate + run.

## Scholar
busybox multicall: argv[0]="busybox" selects the dispatcher, argv[1]="echo" the applet, argv[2]="cowbb17" the operand. The same `linux /bin/busybox echo ...` already works at the top level (qreg), so the env[] + auxv that cow_exec_jump supplies are sufficient (echo needs no env). argv passthrough (v3.96) carries the applet name + operand; the dynamic loader (v3.97) relocates busybox + ld-musl. Proof = busybox's own stdout `cowbb17` AND the parent's post-reap `forkexec4-prog-17 launched`.

## Engineer
Surface: programs/forkexec4.c + build.sh + build_all staging + qforkexec4.ps1 (port 55623, 18 s drain). No .c kernel edits. Escape nothing in the "cowbb17" regex (no metachars).

## Pathfinder
This is the milestone that matters: a real, substantial dynamic app (busybox = a whole BUSYBOX userland in one binary) launched as an isolated child process via fork+exec, then reaped. It is the direct template for `shell -> browser` / `shell -> claude` / `shell -> steam`. The launcher is now proven against a real-world binary, not just test stubs.

## Decision
UNANIMOUS: demonstrate on the v3.97 path with forkexec4.c (no kernel change). VERIFIED `linux cow:/forkexec4` → `cowbb17` (busybox echo ran in the COW child) + `forkexec4-prog-17 launched` (parent reaped), exit 0, ENOSYS none; kernel unchanged, boot_smoke PASS, node + forkexec1-3 green. Shipped v3.98.0.
