# Guardian Council — v3.180.0: bigger window surfaces

Question: every recent screenshot shows tiny windows — the client surface g_wbuf[8][WSURF_MAX] is capped at 160x120, so snapped/maximized clients are a solid fill and no window can show real content. Raise the cap so a window can render a real viewport (a terminal/browser pane).

## Architect
The cap is a single #define (WSURF_MAX) plus a clamp in efi_wm_resize. Every g_wbuf access is already bounded by WSURF_MAX, and per-window w/h drive si=ry*w+rx — so raising WSURF_MAX is mostly a #define change that LETS bigger surfaces through without altering any existing small-window math. Raise it to 320x240 (4x the area) and relax the resize clamp to match. Vote: a #define bump + the resize clamp.

## Sentinel
The risk is twofold: (1) behavior change for existing windows, (2) the BSS/binary budget. (1) is clean: for a 100x70 window, si max ~7000 < 19200 < 76800 — every existing access yields the same value, so wmtext/wmwrap/wmcc/wmtiled/wmsnap are BYTE-BEHAVIOR-IDENTICAL; only an OPT-IN bigger window uses the new capacity. (2): g_wbuf is .bss (zero-init) — it is NOT stored in the PE file, so the binary stays 795136 bytes; only the in-memory SizeOfImage reservation grows ~1.84MB, which the EFI loader handles. MEASURE the binary + boot_smoke after; the boot-confirm probe (wmsnap on the new kernel) already passed. Vote: YES, byte-identical for small windows, binary unchanged, boots.

## Scholar
Verify host-side that a window genuinely renders PAST the old cap: present a 300x200 surface filled with a recognizable color (0xFF2A3550); read a DEEP client pixel at (250,170) → si=170*300+250=51250, which is >= the OLD cap (19200) but < the NEW cap (76800). With the bigger surface it reads the fill (0xFF2A3550); with the old cap it would read 0 (black, drawn for si>=WSURF_MAX). Assert deep==0xFF2A3550 && deep!=desktop-bg → this distinguishes the bigger surface from both the old cap AND empty desktop. Then a screenshot shows a genuinely bigger window with content. Vote: deep-pixel readback (the (250,170) test is the proof) + screenshot.

## Engineer
WSURF_MAX 160*120 -> 320*240. efi_wm_resize clamp w<=160/h<=110 -> w<=320/h<=240 (w*h<=WSURF_MAX still binds). No other change — present/text/puts/write/fill/draw all already bound by WSURF_MAX and just gain headroom. wmbig.c presents a 300x200 slate window, writes 12 content lines, asserts the deep pixel == the fill, parks for a screenshot. Vote: a two-line kernel change + one prog.

## Pathfinder
A real viewport is the prerequisite for real app content — a browser pane, a terminal, an Electron window can't live in 160x120. 320x240 is a real content area (4x). Honest limit: the text-line HISTORY (WM_TLINES) still scrolls, and snapped/maxed clients are still a solid fill (a true full-screen client would need an even bigger or dynamic surface) — but the per-window surface is genuinely big now. Vote: ship it, marker wmbig-17, screenshot the big window.

## Verdict — UNANIMOUS
Ship bigger window surfaces (marker `wmbig-17`): WSURF_MAX 160x120 -> 320x240 (a #define) + the efi_wm_resize clamp relaxed to match. Every existing g_wbuf access is bounded by WSURF_MAX and unchanged for small windows -> wmtext/wmwrap/wmcc/wmtiled/wmsnap byte-behavior-identical; only opt-in bigger windows use the new capacity. g_wbuf is .bss so the binary stays 795136 bytes; the in-memory reservation grows ~1.84MB and boots (confirmed). wmbig.c presents a 300x200 window and proves a deep pixel (250,170) — past the old cap — renders the surface fill + a screenshot. Honest limits: WM_TLINES text history still scrolls; snapped/maxed clients are still a solid fill. Re-verify wmtext/wmresize/wmwrap/wmcc/wmtiled/wmsnap/wmkbd + boot + qreg. Revert to backup if the binary bloats or boot breaks.
