# Guardian Council — user32 GUI window, sub-step a (v2.27.0)

**Task:** Make a real Win32 program open a visible Amni-Core window
(RegisterClass + CreateWindowEx + ShowWindow).

- **Architect:** Map an HWND onto the OS's existing window system (`gfx_win_open` →
  `gG.wins[]`) rather than inventing a parallel one. Use an `app_id` outside the dock
  range (32) so the win32 window gets chrome + taskbar but no dock icon. GUI handlers
  live in `efi_main.c` (gfx-aware), NOT `win32_thunks.c` (which must stay host-linkable).
- **Sentinel:** Imports route through a combined `efi_win_resolve` that falls back to
  the console resolver — don't fork the resolver. Copy `lpWindowName` into a persistent
  buffer (win_t.title stores the pointer; the guest image gets freed after exit).
- **Scholar:** WNDCLASSA and WNDCLASSEXA share offsets for the fields we read
  (lpfnWndProc@8, lpszClassName@64) — one reader serves both. Do 64-bit first (no GDT;
  the future WNDPROC callback is a plain x64 call).
- **Engineer:** Verify visually in QEMU (the window appears titled + in the taskbar);
  the GUI handlers are gfx-dependent so they can't run in the host test harness —
  keep that honest, don't add a meaningless host group.
- **Pathfinder:** Sub-step (a) of the GUI arc. Next: GDI paint into the per-window
  buffer, then the cooperative message loop + WNDPROC dispatch.

**Verdict (5/5):** Add the user32 layer + AMNI_APP_WIN32 render + efi_win_resolve +
winhello_gui, verify in QEMU. Ship v2.27.0 (skip 2.26 per creed).
