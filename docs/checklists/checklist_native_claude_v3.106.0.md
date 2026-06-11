# Checklist — v3.106.0: WebAssembly memory works (V8 guard-reservation mmap fix)

- [x] Scan node_plan.md (v3.105 claude version prints then undici WASM OOM)
- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.106.md)
- [x] Back up revert targets (backups/linuxabi.c.v3.106.bak, efi_syscalls.c.v3.106.bak)
- [x] TRACE: added a temporary mmap (len:prot:flags@addr =ret) trace in linuxabi.c case 9 for len>=256MB
- [x] CAPTURED: V8 WASM reservation = M28000f000:0:4022 = ~10GB, prot=0 (PROT_NONE), flags=0x4022 (ANON|PRIVATE|NORESERVE) -> -12 (ENOMEM), retried; an earlier 537MB prot=0 (node heap) SUCCEEDED
- [x] FIX: efi_syscalls.c efi_sys_mmap -> (prot==0 && len>=0x100000000) cap len to 0x10000000 (256MB), return the address; prot!=0 + <4GB unchanged
- [x] Removed the debug trace from linuxabi.c case 9
- [x] Build clean
- [x] VERIFIED qclaudecli.ps1: the 10GB reservation now returns a valid addr (=34000000); `node /claude/cli.js --version` -> 2.1.112 (Claude Code) + EXITS CODE 0 (was code 1 / WASM OOM) -> undici llhttp WASM instantiated
- [x] NO regression: boot_smoke PASS; node green (True/True); cap is precisely scoped (prot==0 && >=4GB only -> node heap + all RW mmaps unchanged)
- [x] busybox + rg + mmaploop + TLS handshake + verified TLS still green (qreg + qforkexec7/9)
- [x] full qreg ALL-REG-PASS
- [x] CHANGELOG.md + node_plan.md + architecture-map.md updated
- [x] VERSION bump 3.105.0 -> 3.106.0
- [x] commit + push origin/master
