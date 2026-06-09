# Guardian Council — wine CRT (msvcrt) so a standard console .exe runs

**Task:** Extend the Win32 shim with a minimal C runtime (msvcrt.dll) so a real,
standard C program — one that calls `printf`/`sprintf`/`malloc`/`free`/`strlen`/
`strcmp` — links and runs unmodified on Amni-Core, host-verified end to end.

- **Architect:** Resolve CRT names in the *same* `amni_win32_resolve` chain (names
  don't collide with kernel32), keep the resolver dll-agnostic. Synthesize
  `msvcrt.lib` and link it into every guest; unreferenced symbols add no import.
- **Sentinel:** `printf`/`sprintf` must be bounded internally — format into a fixed
  stack buffer, never trust the format string to fit. malloc bumps the existing
  1 MiB heap (shared with HeapAlloc); free is a safe no-op. No 6 in the version
  (creed): land as **v2.18.0**.
- **Scholar:** Use `__builtin_va_*` (MS x64 ABI on both the freestanding EFI build
  and the host test build — they match the guest's MS ABI calls). One core
  `crt_vsnfmt` powers printf/sprintf/snprintf — no duplicate format logic.
- **Engineer:** Verify on the HOST via the existing `test_pe_run` pipeline (real
  machine-code execution + IAT bind) by running a new `winmsvc.exe` — that makes
  the win a green, automatic test, not a one-off screenshot. Also boot + qwine.
- **Pathfinder:** This is the down-payment toward a CRT-heavy app (amni-browse's
  deps assume libc). Next rungs: `CreateFileW`/wide APIs, GetEnvironment, then
  32-bit Win32, then user32/gdi32 + fiber message loop.

**Verdict (5/5):** Add CRT to `win32_thunks.c`, one `crt_vsnfmt` core, synth
`msvcrt.lib`, new `winmsvc.c`, host-verify through `test_pe_run`. Ship v2.18.0.
