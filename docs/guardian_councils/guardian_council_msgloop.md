# Guardian Council — Win32 message loop, sub-step c (v2.29.0)

**Task:** Run a real event-driven Win32 app — GetMessage/DispatchMessage loop calling
the guest's WNDPROC.

- **Architect:** A single global message queue (one GUI app at a time). DispatchMessageA
  calls the guest WNDPROC via its stored fn ptr as a normal C call — same address space,
  same MS x64 ABI, so the nested guest call needs no special machinery.
- **Sentinel:** GetMessage must return 0 on WM_QUIT so the loop terminates (and 0 on
  empty as a safety net against infinite loops). Reset the queue per app (CreateWindow).
  Don't auto-close the window on WM_DESTROY so it persists for the screenshot.
- **Scholar:** Seed WM_PAINT + WM_DESTROY on ShowWindow for a headless run; the WndProc
  paints then PostQuitMessage → WM_QUIT. This is the standard structure — only the
  message *source* is synthetic (real input routing comes later). Honest.
- **Engineer:** Verify BOTH that the WndProc-painted content appears AND that the
  program exits (loop terminated) — a hang would mean the callback or quit path broke.
- **Pathfinder:** This is the core of event-driven Win32 — the model amni-browse needs.
  Next: the 32-bit GUI path, then controls/richer GDI.

**Verdict (5/5):** Add the queue + Get/Dispatch/Translate + WNDPROC call + PostQuitMessage,
build winmsg_gui, verify paint + clean exit in QEMU. Ship v2.29.0 (prime).
