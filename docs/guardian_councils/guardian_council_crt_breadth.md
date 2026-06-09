# Guardian Council — Win32 console breadth (v2.25.0)

**Task:** Broaden the kernel32/CRT surface so a substantial real console .exe runs.

- **Architect:** Add to the existing dll-agnostic `amni_win32_resolve` chain; reuse
  the file-handle table for the CRT FILE* family (fopen→wf_open) so no new I/O stack.
- **Sentinel:** `__acrt_iob_func` returns stdout/stderr sentinels routed to the
  console writer — `crt_fout` distinguishes sentinels from real file handles. Be
  honest about limits: `VirtualAlloc` bumps the 1 MiB heap (large requests fail, not
  faked). Time/perf APIs return monotonic-ish placeholders (no RTC in the shim).
- **Scholar:** `vsnprintf` just forwards the guest's va_list (MS x64 va_list IS a
  char*) into the existing `crt_vsnfmt` — no duplicate format logic.
- **Engineer:** One real program (`wincon2.c`) exercises every new path; verify host
  (`test_pe_run`) + QEMU. Low risk (pure C handlers, no GDT/asm).
- **Pathfinder:** This is the CRT a GUI app's startup also needs; next is the
  user32/gdi32 window layer + message loop.

**Verdict (5/5):** Add the handlers + resolver entries + defs + wincon2, verify both
ways. Ship v2.25.0.
