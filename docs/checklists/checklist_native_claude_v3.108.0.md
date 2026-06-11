# Checklist — v3.108.0: fs-mutation syscalls + correct access(2) -> real Claude CLI creates ~/.claude

- [x] Scan node_plan.md (v3.107 access + CLI fs-setup ENOSYS frontier)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.108.md)
- [x] Back up revert targets (backups/{linuxabi.c,efi_syscalls.c,efi_file.c,exec.h}.v3.108.bak)
- [x] efi_file.c: amni_efi_dir_create (EFI open MODE_CREATE + EFI_FILE_DIRECTORY attr) + efi_file.h decl
- [x] exec.h: +sys_mkdir/sys_unlink/sys_access api fields
- [x] efi_syscalls.c: efi_sys_mkdir (efi_path_wide->amni_efi_dir_create), efi_sys_unlink (->amni_efi_file_delete), efi_sys_access (direct EFI open MODE_READ, NO dir-listing fallback) + api wiring
- [x] linuxabi.c: 83/258->mkdir, 87/263->unlink, 90/91/268->0 (no-op), 235/261/280->0 (no-op), 21+269->sys_access (corrected)
- [x] FIXED access correctness: v3.107 sys_open-based access returned 0 for missing files (dir-listing fallback) -> broke the CLI config check; now sys_access direct-EFI-open is correct (-2 for absent)
- [x] accesstest.c restored to test BOTH cases (existing->0 AND absent->-1)
- [x] Build clean (no duplicate-case)
- [x] VERIFIED qaccesstest.ps1: accesstest-ok-17 (both cases correct now)
- [x] VERIFIED `node /claude/cli.js -p hi`: now CREATES /.claude (mkdir works) + reaches config-setup (reads /.claude/.config.json) -- was ENOSYS at fs-setup (83/87/90/280). The CLI advanced significantly.
- [x] NEXT GAP documented: config file ends up EMPTY ("Unexpected end of JSON input") -- the CLI config write/read produces empty; likely atomic write-temp-then-rename (rename 82 still ENOSYS) or open-with-create reading the empty file. (Diagnostic thello5 subdir-write probe hung -- separate, to investigate.)
- [x] NO regression: boot_smoke PASS; node green (True/True); claude --version still 2.1.112 + exit 0; busybox/rg green
- [x] full qreg ALL-REG-PASS
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.107.0 -> 3.108.0
- [x] commit + push origin/master
