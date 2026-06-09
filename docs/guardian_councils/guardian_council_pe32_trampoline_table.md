# Guardian Council — PE32 trampoline table (v2.23.0)

**Task:** Make 32-bit code call the REAL kernel32 handlers (GetStdHandle, WriteFile,
ExitProcess) through a per-import stdcall trampoline table, printing real output.

- **Architect:** One naked 64-bit dispatcher shared by all imports; each IAT slot →
  a tiny 32-bit stub that loads its import index and far-jmps to the dispatcher.
  Arity handled by a C `pe32_call` switch (lets the compiler emit the correct MS x64
  ABI call for 1–5 args). Reuse `seg32_probe` for the entry/exit transition.
- **Sentinel:** No serial busy-wait inside the cli window (capture to memory, replay
  after). ExitProcess special-cased to unwind to the orchestrator, not the program.
  Asm-referenced globals need external linkage or the compiler strips them.
- **Scholar:** Compat-mode `mov eax/esp` doesn't zero-extend → dispatcher cleans rsp.
  The orchestrator's inline-asm clobber list MUST cover every volatile reg the C
  dispatch/handlers touch (rcx/rdx/r8-r11) — else delayed corruption.
- **Engineer:** Verify live: 32-bit code prints via the real WriteFile handler +
  exits 0. The "prints correctly but crashes seconds later" symptom pinned the
  clobber-list bug (serial passed, screenshot didn't — the tell).
- **Pathfinder:** This is the whole dispatch path. Running the actual win32hi.exe is
  now just loading its bytes sub-4GB + pointing its IAT at these trampolines.

**Verdict (5/5):** Build the dispatcher + trampoline table + pe32demo, verify live,
fix the clobber-list crash. Ship v2.23.0 (prime).
