# Guardian Council — v3.126.0: a scrolling multi-line text window (terminal/console basis)

Question: windows can show ONE string (AMNI_WM_TEXT). Apps need a scrolling text region — a log/console/terminal that appends lines and scrolls when full. Add it safely.

## Architect
A terminal is a ring of text lines + a renderer. Give each window a small line buffer (g_wtext[id][LINES][COLS]) + a line count (g_wt_n[id]). AMNI_WM_PUTS appends a line; when full, shift up (drop the oldest) and append at the bottom; then clear the surface to a bg and redraw every line via the existing kgo_text. wm_composite shows it. Vote: per-window line ring + PUTS.

## Sentinel
efi_syscalls.c only — additive. A new ioctl number (0x4157000A) + one function (efi_wm_puts) + two static arrays + a single g_wt_n[id]=0 reset at present-time (so a reused window slot starts with an empty console). No existing path (present/click/move/poll/inject/text/fill/close, wm_composite, amni_wm_blit, ownership, the fb ioctls, mmap) changes behavior. Bounded: LINES=6, COLS=20, copy clipped to COLS-1, surface fill clipped to WSURF_MAX. Vote: SAFE.

## Scholar
Verification must prove BOTH multi-line AND scroll, by pixels not text-decoding. Write 6 lines of increasing length ("1","22",...,"666666") to fill a 6-line window; count white glyph pixels in row 0's band (top0, the "1") and row 5's band (bottom, has glyphs). Then PUTS a 7th line ("7777777") → the window scrolls, so row 0 now shows "22". Re-count row 0 (top1). top1 > top0 (2 digits vs 1) proves the lines scrolled up; bottom-row glyphs prove multi-line. Vote: pixel-band counts before/after.

## Engineer
wmterm.c: present a 160x100 dark window; puts the 6 lines; bandcount(row0)=top0, bandcount(row5)=bot; puts "7777777"; bandcount(row0)=top1; assert id>=0 && top0>0 && bot>0 && top1>top0 && bot1>0 → wmterm-17 (echo top0/top1 for transparency). Screenshot: the window persists → a long-drain screendump shows the scrolled console. Vote: ship it.

## Pathfinder
This is the most app-like visible rung yet — a real console window. It's the surface a terminal emulator, a log viewer, or Claude Code's own output would render into. Next: line-wrap + a cursor + colored runs; or feed a pipe's bytes into a window (wire stdout→PUTS). Vote: ship; richer console formatting later.

## Verdict
UNANIMOUS: add a per-window line ring + AMNI_WM_PUTS ioctl 0x4157000A {id, fg, bg, str_ptr} (append + auto-scroll + redraw via kgo_text) — additive, bounded, efi_syscalls.c only. Verify wmterm-17 (multi-line + scroll by pixel-band counts) + a screenshot of the scrolled console + no regression across boot/node/WM(click/drag/realdrag/text/clock/close/own)/fork/TLS/claude + qreg + suite.
