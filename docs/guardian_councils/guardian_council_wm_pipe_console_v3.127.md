# Guardian Council — v3.127.0: a program's piped output rendered in a console window

Question: v3.126 gave a window a per-line PUTS. A terminal renders a raw read() chunk — bytes with embedded newlines — not one tidy line at a time. Add the "feed a byte chunk into a console" primitive and wire a real pipe through it.

## Architect
A terminal's data path is: read(fd) → a buffer of bytes (with \n) → split into lines → render + scroll. PUTS is one line; the missing piece is AMNI_WM_WRITE(id, fg, bg, buf, len): split buf on '\n' and append each segment as a line (reusing the v3.126 ring + scroll), render once at the end. Refactor PUTS to share a wm_pushline/wm_render pair. Vote: AMNI_WM_WRITE + shared helpers.

## Sentinel
efi_syscalls.c only, additive: a new ioctl number (0x4157000B) + one function (efi_wm_write) + a behavior-preserving refactor of efi_wm_puts into wm_pushline+wm_render (wmterm must stay byte-identical -> qwmterm re-verified). The pipe path uses the EXISTING efi_sys_pipe (case 22) + read/write (0/1) — no new syscalls. Bounded: line copy clipped to COLS-1, surface fill clipped to WSURF_MAX, len guarded >0. Vote: SAFE if wmterm re-passes after the refactor.

## Scholar
Prove the bytes traversed a real pipe, not a direct call. The test writes an 8-line blob to a pipe write fd, reads it back from the read fd (assert the read length == the blob length), then AMNI_WM_WRITE the read bytes. The window holds 6 lines, so the 8 lines scroll → all 6 rows show glyphs (L3..L8). Assert pipe created (==0), write len == read len == blob len, and 6 rows have glyph pixels. Vote: length-match + 6-row pixel readback.

## Engineer
wmpipe.c: present a dark console; pipe(pf); write(pf[1], BLOB); read(pf[0], rb); WM_WRITE(id, white, bg, rb, rl); bandcount rows 0..5; assert id>=0 && pipe==0 && wl==blen && rl==blen && r0>0 && r5>0 && rows==6 → wmpipe-17 (echo rows + rl). Screenshot: the console persists → screendump shows L3cc..L8hh. Vote: ship it.

## Pathfinder
This is the terminal-emulator behavior: a window that shows a program's output, fed over a pipe. The next step is the live loop (a child's stdout dup2'd to a pipe whose drain feeds WM_WRITE every chunk) — that's the surface Claude Code's output would land in. Vote: ship; the live child-stdout loop is the follow-up.

## Verdict
UNANIMOUS: add AMNI_WM_WRITE ioctl 0x4157000B {id, fg, bg, buf_ptr, len} (chunk → split on \n → append/scroll → render) + refactor PUTS to share wm_pushline/wm_render — additive, bounded, efi_syscalls.c only. Verify wmpipe-17 (a real pipe's bytes rendered into the console, length-matched + 6-row readback) + a screenshot + no regression (esp. qwmterm after the refactor) across boot/node/WM/fork/pipe/TLS/claude + qreg + suite.
