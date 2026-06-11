# Guardian Council — v3.108.0: fs-mutation syscalls + correct access(2) → the real Claude CLI creates its ~/.claude config dir

Question: the real Claude CLI (`node /claude/cli.js -p hi`) ran past --version into its filesystem-setup stage and ENOSYS'd on mkdir(83)/unlink(87)/chmod(90)/utimensat(280). Implement them so the CLI can set up its config directory.

## Architect
The EFI SFS already creates/deletes files (amni_efi_file_create/delete) but not directories. Added `amni_efi_dir_create` (EFI open with MODE_CREATE + the EFI_FILE_DIRECTORY attribute). New g_lx_api callbacks: sys_mkdir (efi_path_wide → amni_efi_dir_create), sys_unlink (efi_path_wide → amni_efi_file_delete), sys_access (a CORRECT existence check — see below). chmod/fchmod/fchmodat + utimensat/utimes/futimesat → no-op success (the OS FS has no perms/mtimes; CLIs tolerate this).

## Sentinel (the access correctness fix)
v3.107's access(21) was implemented via sys_open, which falls back to directory-listing for a missing path and so returned 0 (exists) for non-existent files. That broke the CLI: it checked /.claude/.config.json via access → got "exists" → read it → empty → "Unexpected end of JSON input". FIX: a dedicated `sys_access` that does a direct EFI open (MODE_READ, no dir-listing fallback) — exists → 0, else -2. Now correct for BOTH files and dirs. accesstest verifies both the positive (existing → 0) AND negative (absent → -1) cases. fs-mutation syscalls are real + used widely → verify boot+node+busybox+rg+claude-version stay green.

## Scholar
With mkdir/unlink/chmod/utimensat + correct access, `node /claude/cli.js -p hi` now runs MUCH further: it CREATES `/.claude` (mkdir works) and reaches its config-setup stage (it reads /.claude/.config.json). The remaining gap: the config file ends up EMPTY ("Unexpected end of JSON input") — the CLI's config write/read produces an empty file (likely an atomic write-temp-then-rename where rename(82) is still ENOSYS, or the CLI open-with-create reads the just-created empty file). That is the NEXT frontier, documented.

## Engineer
efi_file.c: amni_efi_dir_create. exec.h: +sys_mkdir/sys_unlink/sys_access. efi_syscalls.c: efi_sys_mkdir/unlink/access + wiring. linuxabi.c: 83/258→mkdir, 87/263→unlink, 90/91/268→0, 235/261/280→0, 21+269→sys_access. accesstest.c restored to both-case. No change to the default fork/exec/clone path.

## Pathfinder
This is concrete progress along the real Claude CLI: it now builds its config directory on a from-scratch OS. Each syscall closed walks the CLI further. The next step (the empty config) is a write/rename detail; after it the CLI reaches model/auth/network — and the transport (verified TLS), clock, fs, and WASM are all already proven.

## Decision
UNANIMOUS: ship mkdir/unlink/chmod/utimensat + the corrected access(2). VERIFIED: accesstest-ok-17 (both cases now); `node /claude/cli.js -p hi` creates /.claude + reaches config-setup (was ENOSYS at fs-setup). boot_smoke PASS, node green, claude --version still 2.1.112 + exit 0. Document the empty-config (rename/atomic-write) next gap. Shipped v3.108.0.
