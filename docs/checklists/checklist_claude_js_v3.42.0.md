# Checklist — v3.42.0 JS-era Claude Code bundle runs on our Node

- [x] Backups → `backups/{linuxabi.c,fetch_node.sh}.v3.42.0.bak`
- [x] Registry bisect: **2.1.112 = the last pure-JS Claude Code** (`bin: cli.js`, 49MB unpacked); native-binary switch landed at 2.1.140 (thin installer; 2.1.100=last sizable cli.js, 2.1.112 last with cli.js in package)
- [x] fetch_node.sh downloads + stages the JS package (cached build/claude_code_stage/js, gitignored) → guest /claude/cli.js (13.7MB) + package.json
- [x] pread64(17) + pwrite64(18) + preadv(295) implemented (lseek-save/seek/io/restore) — cli.js hit pread64; radar dropped `425 17` → `425`
- [x] VERIFIED: cli.js (13.7MB official bundle) LOADS, ld.so links the closure, the bundle EVALUATES top-level + runs the XPA() entry, exits 0 — radar clean (425 io_uring only, intentional). The real Claude Code JS runs on Amni-Core's Node.
- [~] OPEN (honest): `--version` string does not reach stdout (0 writes to fd 1, exit 0). argv confirmed correct (`ARGVLEN:3 ARGV2:--version`). XPA's version branch is synchronous at function top, yet no output. In-VM instrumentation was unreliable this iter (vvfat caching + a surrogateescape round-trip corrupted a patched copy; an ESM `require`-before-`createRequire` injection broke syntax). Scope v3.43.0: a clean in-guest harness (CJS preload via `-r`, or a wrapper that forces `process.stdout.write` + a drain before exit) to see whether XPA is reached and whether console.log output is being swallowed (TTY async-write dropped on a hard process.exit is the leading hypothesis — verify by making stdio a non-TTY pipe / forcing fsync).
- [x] run_tests ALL GREEN; boot_smoke PASS
- [x] Regressions ALL GREEN: flagship all-four, cli.js exit0+radar-clean(425), qdyn muslthread, busybox execve→Linux, qpoll
- [x] changelog + node_plan + arch-map + memory + USB (696832 B) + commit/push
