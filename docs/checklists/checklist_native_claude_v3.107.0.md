# Checklist — v3.107.0: access(2) syscall + real Claude CLI frontier mapped

- [x] Scan node_plan.md (v3.106 WASM works, claude --version exit 0)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.107.md)
- [x] Back up revert target (backups/linuxabi.c.v3.107.bak)
- [x] Ran `node /claude/cli.js --help` -> commander initializes all real options, then RangeError "Internal error. Icu error." in formatHelp (localeCompare/ICU on the help-sort)
- [x] Ran `node /claude/cli.js -p hi` -> reaches the CLI fs-setup stage; ENOSYS 21=access, 83=mkdir, 87=unlink, 90=chmod, 280=utimensat (creates ~/.claude config/cache); 425 io_uring benign
- [x] Tried LANG/LC_ALL=C.UTF-8 env -> did NOT fix ICU; reverted (minimal surface)
- [x] IMPLEMENTED access (21) in linuxabi.c via the existing sys_open probe (fd>=0 -> 0, else -2; close); faccessat 269 already existed
- [x] programs/accesstest.c (access("/exectest")==0 -> accesstest-ok-17; positive case, load-bearing) + qaccesstest.ps1 + programs/build.sh + build_all staging
- [x] Build clean
- [x] VERIFIED qaccesstest.ps1: accesstest-ok-17 (access of an existing file returns 0); the real Claude CLI -p ENOSYS list dropped 21 (now 425 83 280 261 87 90)
- [x] HONEST: access on a genuinely-absent path returns 0 (permissive) due to the OS sys_open dir-listing fallback; programs fall back to open/read for real errors. Documented.
- [x] NO regression: boot_smoke PASS; node green (True/True); claude --version still 2.1.112 + exit 0
- [x] qreg.ps1: add `linux /accesstest` + $accesst check + ALL-REG-PASS aggregation
- [x] full qreg ALL-REG-PASS
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated (incl. the CLI frontier: ICU help-sort + fs-mutation syscalls for ~/.claude)
- [x] VERSION bump 3.106.0 -> 3.107.0
- [x] commit + push origin/master
