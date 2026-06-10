# Checklist — v3.55.0: real ripgrep (Rust) runs on Amni-Core 🎉

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.55.md)
- [x] Recon: bun absent (skip reproducer); ripgrep present (vendor/ripgrep/x64-linux/rg, static-PIE ET_DYN, no interp)
- [x] Backups → backups/{fetch_node.sh,efi_syscalls.c,linuxabi.c}.v3.55.0.bak
- [x] Stage rg → /usr/bin/rg + /rghay.txt via fetch_node.sh (gitignored; reproducible)
- [x] qrg.ps1 runner (rg --version + rg NEEDLE /rghay.txt)
- [x] CAPABILITY 1: MADV_DONTNEED (28) zeroes the range → jemalloc "MADV_DONTNEED does not work" warning ELIMINATED (verified)
- [x] CAPABILITY 2: tkill(200)/tgkill(234) terminate the process on fatal signals (2/6/9/11/15) → abort()/raise() works instead of infinite hang (verified: rg exit 134 on the missing-poll abort, no hang)
- [x] DIAGNOSED via exit-time radar (unblocked by cap 2): poll (syscall 7) was the missing piece causing rg's abort
- [x] CAPABILITY 3: poll(7) + ppoll(271) implemented (readiness scan via efi_fd_readable/writable + cooperative pump/park; honors timeout)
- [x] VERIFIED: `rg --version` → `ripgrep 14.1.1` (+pcre2, SIMD, PCRE2 10.43 JIT), exit 0, ENOSYS none
- [x] VERIFIED: `rg NEEDLE /rghay.txt` → `NEEDLE seventeen 17` + `another NEEDLE here`, exit 0, ENOSYS none
- [x] rg added to qreg regression (ripgrep 14 --version + regex search)
- [x] Diagnostic trace gate reverted (has_interp gate restored; static binaries untraced in production)
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg (pending final confirm with rg)
- [x] changelog + node_plan + arch-map + version 3.55
- [ ] commit + push origin master
- [ ] ScheduleWakeup v3.55→next
