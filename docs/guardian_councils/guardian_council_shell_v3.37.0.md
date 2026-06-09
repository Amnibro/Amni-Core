# Guardian Council — v3.37.0: a stock shell runs scripts (job-control syscalls + quote-aware argv)

## The question
Can a stock binary run a real shell script on Amni-Core? (npm + Claude Code install/postinstall scripts are `sh`.) Probing `busybox sh -c '…'` surfaced two concrete gaps.

## Evidence
- `busybox sh -c 'echo …; pwd; uname'` STARTED (ld.so → busybox → sh applet), installed job-control signal handlers (SIGCHLD/SIGINT/SIGQUIT/SIGTERM via rt_sigaction), then hit **ENOSYS on syscall 110 = `getppid`**.
- After implementing getppid+siblings, ENOSYS went to **none**, but the script was mangled: sh reported "unterminated quoted string" because the **`linux` command's argv parser split purely on spaces** — `sh -c 'echo a; pwd'` shattered into `[sh, -c, 'echo, a;, pwd']`, so `-c` got `'echo` (one quote, unterminated).

## Guardians
- **Architect:** Two faithful, minimal fixes. (1) Process-id/job-control syscalls (getppid/getpgrp/setsid/getpgid/getsid → our pid/sid identity; setpgid → 0) — a single-process model with sane identity values. (2) Quote-aware argv in the `linux` command (single + double quotes, strip + join) — standard shell tokenization, the correct ABI for passing `sh -c` scripts and any spaced/quoted arg.
- **Sentinel:** getppid≠getpid (0 vs 1) keeps "init"-like consistency; no syscall returns a value a shell mis-reads. The argv change only affects the `linux` command (not run/wine/mac/autorun → boot_smoke unaffected) and is a strict superset of space-splitting for unquoted args (node --version, busybox ls, dynhello all have no quotes → identical parse). Verify the regression battery.
- **Scholar:** x86-64: 110 getppid, 111 getpgrp, 112 setsid, 121 getpgid, 124 getsid, 109 setpgid. A shell uses these for job control; returning the process's own identity (single-process) is correct for our model. POSIX `sh -c <one-arg>` requires the quoted script to arrive as a single argv entry.
- **Engineer:** Tiny: one case-merge in linuxabi + a ~1-line quote-aware inner loop in efi_main argv. The quote loop handles quotes *within* a token (`a'b c'd` → `ab cd`), single AND double.
- **Pathfinder:** A working shell (builtins + `;` + `for`/`while`/`if` + `&&`/`||`) is a massive "ANY Linux binary" rung — most install scripts are mostly builtins + control flow. External-command exec (fork+execve, the multi-process model) is the next rung, honestly scoped.

## Verdict (5–0)
Implement the process-id/job-control syscalls + quote-aware argv. Verify `busybox sh -c` runs echo/pwd/`;`/`for` (exit 0, ENOSYS none); no regression to node --version / busybox ls+echo / dynhello / qpoll / suite / boot_smoke. Scope fork+execve (external commands) next.
