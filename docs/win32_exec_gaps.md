# Win32 real-binary execution gaps — roadmap to running real apps

Captured 2026-06-16 by booting Amni-Core and running the new `scan` autorun verb against
**real, unmodified Windows binaries** copied straight off this machine:

| binary | source | direct imports | unresolved (gaps) |
|---|---|---|---|
| notepad.exe | C:\Windows\System32 | 315 | 276 |
| nordvpn.exe | C:\Program Files\NordVPN | 118 | 103 |
| chrome.exe  | C:\Program Files\Google\Chrome | 244 | 216 |

The kernel now LOADS every one of these (PE parse + section map + base relocation + import-table
walk all succeed). What's missing is the Win32/UCRT API surface their imports point at. Each gap
is logged to serial as `WIN-MISS <dll>!<func>` (see `docs/win32_exec_gaps_raw.txt` for the full list).

How resolution works: `efi_win_resolve()` (efi_main.c) matches by FUNCTION NAME only and ignores the
DLL — so the dozens of `api-ms-win-core-*` / `api-ms-win-crt-*` "API set" forwarder DLLs all collapse
onto the same underlying function names. Implement a name once and every DLL that forwards it resolves.

## Priority ladder (lowest rung first — each rung is a real milestone)

### Rung 1 — UCRT bootstrap (reach WinMain). THE gate for every native MSVC app.
Without these the C runtime startup (`__scrt_common_main_seh`) returns before calling WinMain, so the
app does nothing. Most are tiny (no-op / return-0 / trivial). The `_o_*` names are UCRT's internal
"downlevel" aliases of the public functions — alias them to the same impls.
- Onexit/atexit table: `_initialize_onexit_table`, `_register_onexit_function`, `_execute_onexit_table`,
  `_crt_atexit`, `_register_thread_local_exe_atexit_callback` (table can be a fixed array of fn ptrs).
- Init/term: `_initterm`, `_initterm_e` (walk the function-pointer table between two addrs, call each).
- App config (all no-op/return-0): `_set_app_type`, `_set_fmode`, `_set_new_mode`, `_configthreadlocale`,
  `_configure_wide_argv`, `__p__commode`, `_seh_filter_exe`, `_invalid_parameter_noinfo`, `_callnewh`.
- argv/env: `_get_wide_winmain_command_line`, `_initialize_wide_environment`, `_get_initial_narrow_environment`.
- exit path: `_cexit`, `_c_exit`, `_exit`, `exit`, `terminate`, `_purcall`/`_purecall`.
- SEH/EH glue (x64): `__C_specific_handler`, `__CxxFrameHandler3`, `_CxxThrowException`,
  `__current_exception`, `__current_exception_context` (stub: return 0 / hlt — only hit on exceptions).
- wide CRT helpers used early: `wcscmp`, `wcsnlen`, `wcschr`, `wcsrchr`, `_wcsicmp`, `_wtol`,
  `__stdio_common_vswprintf`, `_errno`, `malloc`/`free`/`exit` (`_o_*` aliases of existing win_ impls).

### Rung 2 — KERNEL32 core (the biggest bucket: 250 misses across the 3 apps)
Mostly classic kernel32/kernelbase, surfaced via `api-ms-win-core-*` forwarders. Single-threaded so:
- Critical sections = no-ops: `InitializeCriticalSection(Ex)`, `EnterCriticalSection`,
  `LeaveCriticalSection`, `DeleteCriticalSection`, `TryEnterCriticalSection`.
- TLS: `TlsAlloc`/`TlsFree`/`TlsGetValue`/`TlsSetValue` (small slot array).
- Module/proc: `GetModuleHandleExW`, `GetProcAddress` (route back through efi_win_resolve!), `LoadLibraryExW`.
- File (W variants over existing EFI fs): `CreateFileW`, `ReadFile`, `WriteFile`, `GetFileType`,
  `GetCurrentDirectoryW`, `SetCurrentDirectoryW`, `GetFullPathNameW`.
- Heap: `HeapCreate`, `HeapDestroy`, `HeapReAlloc`, `HeapSize`, `GetProcessHeaps` (front the existing heap).
- Misc no-op/trivial: `SetUnhandledExceptionFilter`, `IsDebuggerPresent`, `GetSystemTimePreciseAsFileTime`,
  `RtlCaptureContext`, `RtlLookupFunctionEntry`, `RtlVirtualUnwind`, `EncodePointer`/`DecodePointer`.

### Rung 3 — USER32/GDI32 GUI (75+21 misses for notepad) → first real window
The existing single-window message loop covers the A-suffix calls; real apps use the **W** variants and
dialogs. Add `RegisterClassExW`, `CreateWindowExW`, `DefWindowProcW`, `GetMessageW`, `DispatchMessageW`,
`LoadStringW`, `LoadAcceleratorsW`, `DialogBoxParamW`, `DrawTextW`, plus GDI W-text: `TextOutW`,
`GetTextMetricsW`, `CreateFontIndirectW`, `GetDeviceCaps`, `CreateCompatibleDC`. Wire to existing gfx prims.

### Rung 4+ — per-app long tail
COMCTL32 (common controls), ADVAPI32/registry (back with an in-memory hive), api-ms-win-core-com (COM
stubs), SHELL32, VERSION. chrome adds `chrome_elf.dll` (its own loader DLL → needs LoadLibrary chain).

## Notes
- `scan <file>` verb (autorun.txt) = load + resolve + log gaps, NO exec → safe survey, never hangs.
- `wine <file>` verb = full load + resolve + EXECUTE (use once Rung 1 lands so WinMain is reachable).
- nordvpn.exe is the lightest real GUI target (103 gaps); notepad is the cleanest MS-signed native app.
