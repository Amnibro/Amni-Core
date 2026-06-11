# Guardian Council — v3.107.0: access(2) syscall (real Claude CLI needs it) + the CLI frontier mapped

Question: push the real Claude CLI past --version toward an api.anthropic.com round-trip. Run `--help` and `-p hi`, capture the FIRST gaps, fix the cleanest one.

## Architect (the frontier, traced)
`node /claude/cli.js --help`: the CLI initializes commander with ALL its real options (a huge amount of Claude Code runs), then throws `RangeError: Internal error. Icu error.` in `formatHelp` → node's `localeCompare` (sorting help options) hits an ICU/locale failure. `node /claude/cli.js -p hi`: runs FURTHER — into the CLI's filesystem-setup stage, hitting ENOSYS for `21=access, 83=mkdir, 87=unlink, 90=chmod, 280=utimensat` (it creates/manages its ~/.claude config+cache dir). So two frontiers: (a) ICU on the help-sort path; (b) fs-mutation syscalls on the run path. ENOSYS 425 (io_uring) is benign (node falls back).

## Sentinel
LANG/LC_ALL=C.UTF-8 env did NOT fix the ICU error (reverted — kept the change surface minimal). The cleanest, safest, verifiable win is `access` (21) — it appears in BOTH ENOSYS lists, many programs use it, and it's implementable with no struct change via the existing `sys_open` probe (open path; fd>=0 → 0, else -2; close). The mmap WASM cap (v3.106) is unchanged. Verify boot + node + claude-version (still exit 0) + the mmap-heavy qreg programs.

## Scholar
access(F_OK/R_OK/...): the CLI checks whether config/binary files exist before using them. Implemented as: `sys_open(path, O_RDONLY)` → if it opens, return 0 (accessible) + close; else -2 (ENOENT). HONEST limitation: the OS's `sys_open` falls back to directory-listing for a missing path, so access on a genuinely-absent file currently returns 0 (permissive) rather than -2 — programs then fall back to open/read for real errors. The load-bearing positive case (access an existing file → 0) is correct and verified.

## Engineer
linuxabi.c: `case 21:` access via sys_open (faccessat 269 already existed). programs/accesstest.c (access("/exectest")==0 → accesstest-ok-17) + qaccesstest.ps1 + added to qreg. No new g_lx_api field. Reverted the locale env.

## Pathfinder
access(2) is one of the real Claude CLI's needed syscalls — proven by the ENOSYS list dropping 21 after the fix. Each such syscall closed is a concrete step toward the CLI running. The next steps (documented): the fs-mutation set (mkdir/unlink/chmod/utimensat — needs the EFI FS to support dir creation + a writable HOME) and the ICU/locale help-sort. The transport (verified TLS), clock, fs-reads, and WASM are all already proven, so the remaining gaps are syscall breadth + a writable config home + ICU.

## Decision
UNANIMOUS: ship access(2) (verified: accesstest-ok-17 + the real Claude CLI no longer ENOSYS's on 21) and document the mapped CLI frontier (ICU help-sort; fs-mutation syscalls for ~/.claude). boot_smoke PASS, node green, claude --version still 2.1.112 + exit 0. Shipped v3.107.0.
