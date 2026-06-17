# Amni-Core executable functionality — state & roadmap (2026-06-17)

Consolidates the recent exec/GUI work (v3.315–v3.324) and the precise plan for what's left.

## WORKS today (verified on real QEMU, serial)
- **Linux ELF**: hello.elf runs (amni_elf_load + amni_exec_elf).
- **macOS Mach-O**: hellomac runs (amni_macho_load).
- **Windows 64-bit (PE32+) console apps** — all 7 run with correct output:
  hellowin, wincon2 (snprintf/strstr/atol/VirtualAlloc/QueryPerformanceFrequency/fputs/fwrite),
  winenv (cmdline/env/MultiByte<->Wide/WriteConsoleW), winmsvc (msvcrt str*/heap),
  winio2 (real CreateFile/WriteFile/ReadFile/CloseHandle round-trip), wincalc (heap),
  winfile (writes to FS). Real CRT, virtual memory, env, wide-char, file I/O.
- **Windows 64-bit GUI apps** — all 3 paint real windows: winhello_gui, winmsg_gui, winpaint_gui.
  CreateWindowExA -> real gfx window; WM_PAINT -> BeginPaint + the FULL GDI set replayed by
  render_app (TextOut, FillRect, Rectangle, LineTo, Ellipse, SetPixel, RoundRect, DIB/StretchDIBits).
  Output verified via the WIN-GUI serial trace.
- **Robustness**: 32-bit PE (PE32/i386) is detected and SKIPPED with a message instead of #UD-crashing the OS.
- **Import coverage**: notepad/chrome/nordvpn resolve 0 named import gaps (kernel32/user32/gdi32/comctl32 stubs).

## Verification tooling (headless; Defender blocks screenshot automation)
- `pe32_out_tee` mirrors win32 stdout/stderr to serial as `[win-out] ...`.
- `WIN-GUI` trace logs CreateWindow (title+size) and TextOut (text+coords).
- `WIN-LOAD` / `WIN-IMPORTS` / `WIN-EXEC` / `WIN-SCAN` markers.

## GAP 1 — Interactive GUI (biggest)
Today a GUI app runs SYNCHRONOUSLY (amni_exec_pe via setjmp/longjmp): its message loop drains the
queue, win_GetMessageA returns WM_QUIT when empty, the app paints once and EXITS. The window + its
recorded GDI commands PERSIST and stay desktop-managed (move/close/focus work), but the app is dead —
clicks/keys don't reach it, no repaint.

**To make apps live + interactive (design, on proven infra):**
1. Run the GUI app as a **coroutine** with its own stack/CR3 (the coro probe at efi_main.c:3280 proves
   full-context CR3-switching yields work; amni_setjmp/amni_longjmp_cr3 are the primitives).
2. **win_GetMessageA**: if the queue is empty AND the app is the foreground interactive app, *yield*
   to the desktop coroutine instead of returning WM_QUIT. Resume returns the next message.
3. **Desktop frame loop**: each frame, run normally; route input on a win32 window —
   click -> msg_post(WM_LBUTTONDOWN/UP + WM_MOUSEMOVE), key -> WM_KEYDOWN/CHAR, then resume the app
   coroutine so it processes them (button hit-test -> WM_COMMAND -> WndProc).
4. **Repaint**: InvalidateRect -> post WM_PAINT; the app re-records GDI commands; render_app replays.
5. **Safety**: per-yield budget so a runaway app can't wedge the desktop (preemption fallback / cap
   iterations between yields); bounded per-app stacks; close -> WM_CLOSE/WM_DESTROY -> tear down coroutine.

**Verify headless**: inject a synthetic click at the OK button coords, trace WIN-GUI to confirm the app
handled WM_LBUTTONDOWN/WM_COMMAND (e.g. repaint or PostQuitMessage). Best finished with the maintainer watching
the live window (interactivity is inherently visual).

## GAP 2 — Fault isolation
A faulting app currently can halt the OS (the 32-bit #UD case is only band-aided by skipping). General
fix: wrap app execution so a CPU exception (#UD/#GP/#PF) in app context longjmps back to the desktop and
closes just that app's window, instead of the UEFI handler halting. Leverage the existing IDT + the
exec setjmp target (g_exec_jmpbuf); install an app-scoped fault handler that longjmps to it.

## GAP 3 — 32-bit i386 PE execution (the Steam track)
Real PE32/i386 needs a full i386 loader + per-import 32->64 stdcall trampolines (the IAT must point to
32-bit thunks that marshal stdcall args and switch to 64-bit to call our handlers, then return). seg32
already runs real i386 code; pe32_execute is the stub. This is the same i386 ABI work as the i386 Linux
/ Steam path — do them together.

## Recommendation
Console + GUI rendering are solid and shippable. The next leap is **interactive GUI** (Gap 1) on the
proven coroutine infra — implement deliberately with live visual verification. Fault isolation (Gap 2)
makes the whole exec layer daily-driver-safe. 32-bit (Gap 3) unlocks the i386/Steam north star.
