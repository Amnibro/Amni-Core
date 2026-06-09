# Guardian Council — wine args + env + Unicode (v2.19.0)

**Task:** Let a Windows program on Amni-Core read its real command-line args, query
environment variables, and handle wide (UTF-16) strings.

- **Architect:** Thread the *actual* typed command line through `wine` (split exe
  name from args), expose via a settable `amni_win32_set_cmdline`. Share one
  `wf_open` for `CreateFileA`/`W` — no duplicate file logic.
- **Sentinel:** `GetEnvironmentVariableA/W` must follow Win32 semantics (return
  copied length, required-size when buffer too small, set `ERROR_ENVVAR_NOT_FOUND`).
  Wide converters must handle the `-1` (null-terminated) form, explicit length, and
  the measure call (output buffer size 0). Keep `test_pe_run` deterministic — default
  cmdline stays `amni.exe` (the OS sets the real one).
- **Scholar:** A built-in env table is honest for a from-scratch OS (no shell-inherited
  env yet); seed it with real facts incl. `AMNI_BASE=17` (the septidecimal nod).
- **Engineer:** Host-verify through `test_pe_run` as a new green group + live QEMU via
  `qwine_test.ps1 'wine winenv.exe alpha beta 17'` to prove the args reach the guest.
- **Pathfinder:** Args/env/Unicode are table stakes for any real app; this unblocks the
  next rungs (32-bit Win32, then user32/gdi32 + message loop).

**Verdict (5/5):** Add args/env/wide surface to `win32_thunks.c`, thread cmdline in
`efi_main.c` (interactive + autorun), new `winenv.c`, host+QEMU verify. Ship v2.19.0 (prime).
