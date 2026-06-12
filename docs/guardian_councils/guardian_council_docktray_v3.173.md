# Guardian Council — v3.173.0: a live RTC clock in the dock tray (system tray)

Question: the dock (v3.171) + dock-click (v3.172) make a usable taskbar. Add a living desktop element — a live clock in the dock's right edge (a system tray).

## Architect
A ticking clock is the quintessential "alive" desktop element. The dock (wm_dock) is redrawn every compositor frame (wm_composite + amni_wm_blit), so rendering HH:MM:SS at its right edge each frame yields a live clock with no extra plumbing — it ticks as the desktop redraws. Vote: a clock at the right of the dock bar.

## Sentinel
Place the clock at the RIGHT edge (x = W-110) so it does NOT shift the dock cells (which start at the left, bx=8+n*128) — the v3.172 dockclick cell-index math must stay exact. The kernel already reads the RTC (lx_cmos/lx_rtc_epoch in linuxabi.c); add a small local CMOS reader in efi_syscalls.c (outb 0x70 / inb 0x71, BCD->binary, honor the 24h/binary flag) for wm_dock. The read is cheap + harmless; it runs each frame but only when windows exist (the dock is a no-op otherwise). Vote: YES, right-edge clock, cells unshifted.

## Scholar
Verify host-side: present one window so the dock draws; sample the dock bar color at a left pixel (no cell, no clock); count pixels in the clock region (right edge, ~120px) that differ from the bar color — the digit glyphs (a distinct light color) yield a substantial count. Assert traypx >= 30. A screenshot then shows the actual time. The clock TICKS because the compositor redraws every frame (proven by clockwin v3.123) and wm_dock re-reads the RTC each call. Vote: traypx readback + screenshot.

## Engineer
wm_cmos(reg) + wm_rtc(h,m,s) [BCD, 24h] in efi_syscalls.c; wm_dock appends an HH:MM:SS kgo_text at x=W-110 after the cells. docktray.c presents one window, counts clock-region non-bar pixels, parks. No new ioctl. Vote: two helpers + one render line + one prog.

## Pathfinder
A system-tray clock turns the dock into a proper desktop panel — apps on the left, time on the right. With windows + drag + close + minimize + dock + dock-click + a live clock, the multi-process desktop looks and behaves like a real one. Vote: ship it, name it docktray-17, screenshot.

## Verdict — UNANIMOUS
Ship the dock-tray clock (marker `docktray-17`): wm_dock renders a live HH:MM:SS (read from the RTC via CMOS) at its right edge each compositor frame; docktray.c presents a window and verifies the clock glyphs (traypx readback) + a screenshot shows the time. The clock is at the right edge so the dock cells (and the dockclick cell-index math) are unshifted; the read is no-op without windows. Re-verify wmdock/dockclick/wmtask/desktop + all wm probes. Revert to backup on any break.
