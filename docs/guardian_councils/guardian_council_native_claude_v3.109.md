# Guardian Council — v3.109.0: rename(2) + ENOENT-for-missing-files → the real Claude CLI loads its config and advances past config-setup

Question: the CLI's config file came back empty ("Unexpected end of JSON input"). Implement rename and find/fix the real cause so the CLI gets past config-setup.

## Architect
Two things: (1) rename(82)/renameat(264)/renameat2(316) — the EFI SFS has no native rename, so implement it as COPY+DELETE: amni_efi_file_read(old) → amni_efi_file_write(new) → amni_efi_file_delete(old) (new g_lx_api->sys_rename + efi_sys_rename, frees the read buffer). (2) the REAL config-empty cause: amni_efi_file_list returned 0 (not <0) when the EFI directory open FAILED (path doesn't exist), so efi_sys_open built an empty directory-listing fd for a NON-EXISTENT file instead of returning ENOENT. So node's readFileSync('/.claude/.config.json') (a file that doesn't exist yet) got an empty read → JSON.parse('') → "Unexpected end of JSON input". FIX: amni_efi_file_list returns -1 on open-failure (distinguishes "absent" from "real empty dir"); efi_sys_open then returns -2 (ENOENT) for genuinely-missing paths.

## Sentinel
The amni_efi_file_list change is low-risk + more correct: only the OPEN-FAILED case changes (non-existent path → -1 → ENOENT); a real (even empty) directory still opens → 0 entries → unchanged. All 8 callers either guard ne<0 (efi_sys_open: `if(ne<0)return -2`) or loop `for(i=0;i<cnt;i++)` (cnt=-1 → no iterations → safe). rename is a real syscall many programs use. Verify boot + node + busybox + rg (readdir/ls users) + claude-version + the full qreg.

## Scholar (a node diagnostic gotcha, recorded)
While probing, thello5/thello6 appeared to "hang" with no output — RED HERRING: node's `console.log` to a non-TTY is async-buffered via libuv and is LOST if the process exits before the event loop flushes. `fs.writeSync(1, ...)` is synchronous and always lands. So node test scripts that must show output on quick exit should use fs.writeSync(1,...), not console.log. The file ops (write/rename/read) actually worked all along — proven by thello6: rn-start → rn-wrote → rn-renamed → amni-rename:17:{"a":17}.

## Engineer
efi_syscalls.c: efi_sys_rename + wiring. exec.h: +sys_rename. linuxabi.c: 82→rename(a0,a1), 264/316→rename(a1,a3). efi_file.c: amni_efi_file_list open-fail returns -1. thello6.js (rename probe, fs.writeSync) + qrename.ps1.

## Pathfinder
With rename + the ENOENT fix, the real Claude CLI no longer chokes on its config: `node /claude/cli.js -p hi` loads config successfully and runs PAST config-setup into the auth/network stage (it then needs an API key + network — the maintainer's key + a real api.anthropic.com route, the documented remaining frontier). Concrete progress: the CLI is now config-functional on a from-scratch OS.

## Decision
UNANIMOUS: ship rename(2) + the ENOENT-for-missing-files fix. VERIFIED: thello6 amni-rename:17 (rename works root + subdir); `node /claude/cli.js -p hi` no longer prints the config error — it advances past config-setup. boot_smoke PASS, node green, busybox-exec green, claude --version still 2.1.112 + exit 0. Shipped v3.109.0.
