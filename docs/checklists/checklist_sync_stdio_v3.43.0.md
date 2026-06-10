# Checklist — v3.43.0 sync-flush stdio + Claude Code output-layer isolated

- [x] Backups → `backups/{linuxabi.c,test_linuxabi.c}.v3.43.0.bak`
- [x] fstat(5): fd 0/1/2 → S_IFREG (0x81ED) so uv_guess_handle = UV_FILE → SyncWriteStream
- [x] ioctl(16): TTY requests (TCGETS/TCSETS×3/TIOCGWINSZ/TIOCGPGRP/TIOCSPGRP) → ENOTTY (isatty false)
- [x] test_linuxabi fstat pin 0x2000→0x81ED (intentional: sync-flush stdout, redirected model)
- [x] VERIFIED: harness (process.stdout.write + console.log + process.exit(0)) → HARNESS-WRITE + HARNESS-LOG + argv2=--version all print (async-write-on-exit drop FIXED)
- [x] DIAGNOSED honestly: claude --version AND --help → 0 fd-1/fd-2 writes, exit 0 (NOT a flush issue). Bundle overrides process.stdout.write 4× + 41 typeof-Bun checks + a console-no-op path → its own output layer swallows writes in plain-Node. Scoped next.
- [x] run_tests ALL GREEN (incl updated test_linuxabi); boot_smoke PASS
- [x] Regressions ALL GREEN: flagship all-four (console.log sync-flush), busybox ls + sh-execve, qnodenet http200, qpoll
- [x] changelog + node_plan + arch-map + memory + USB (696832 B) + commit/push
- Next (v3.44.0): trap the bundle's process.stdout.write override (CJS -r that survives it) / find the Bun output branch → where do the bytes go; OR pursue the paging-window native 2.1.170 path. Then https.get.
