# Guardian Council — v3.172.0: dock click-to-focus (the dock becomes an interactive taskbar)

Question: v3.171 added a bottom dock showing all open windows. Make it INTERACTIVE — clicking a dock cell raises+focuses that window.

## Architect
The dock draws a cell per used window (index order) at the bottom (y>=H-28), bx=8+n*128, bw=120. To make it interactive, a click in that region maps to cell n=(sx-8)/128 -> the n-th used window -> un-minimize + raise (z++) + focus it. The cell order matches the draw order (both iterate g_wins by index, counting used), so the mapping is exact. Vote: add a dock-region branch to efi_wm_click.

## Sentinel
The existing click handling must stay intact: the top minimized-taskbar branch (sy 8..30) and the window hit-test. The new dock branch keys on sy>=H-28 (the bottom), disjoint from the top taskbar and from where windows live (cascade y<400). So put the dock branch FIRST and return early on a dock hit; everything else is unchanged. wm probes click windows near the top, never the dock region. Vote: YES, dock branch first, existing paths byte-behavior-identical.

## Scholar
Verify host-side: present A (a distinct surface value VA) and B (VB), move B onto A so they fully overlap with B on top; read the top client pixel (== VB, the surface is composited verbatim); click A's dock cell (n=0) via AMNI_WM_CLICK; read the client pixel again (== VA if A raised). Assert before==VB && after==VA. A screenshot then shows A on top + the dock. Vote: before/after client-pixel readback + screenshot.

## Engineer
One branch at the top of efi_wm_click: if (sy in dock region && sx in a cell) -> find the n-th used window, un-hide + z++ + focus + composite + return. dockclick.c presents A/B, moves B over A, reads before, clicks (18,H-14), reads after, parks. AMNI_WM_CLICK 0x41570002 {sx,sy,btn}; AMNI_WM_MOVE 0x41570004. No new ioctl. Vote: one branch + one prog.

## Pathfinder
This turns the dock from a passive indicator into a real interactive taskbar — click an app to bring it forward, the everyday desktop gesture. With windows + drag + close + minimize + the dock + dock-click, the multi-process WM is genuinely usable. Vote: ship it, name it dockclick-17, screenshot.

## Verdict — UNANIMOUS
Ship the dock-click branch in `efi_wm_click` (marker `dockclick-17`): a click in the bottom dock region maps to the n-th open window and un-minimizes + raises + focuses it; dockclick.c verifies by presenting two overlapping windows, clicking the back one's dock cell, and confirming it rose (before=B's surface, after=A's surface) + a screenshot. The top minimized-taskbar branch + window hit-test are byte-behavior-unchanged. Re-verify wmclick/wmclickr/wmtask/wmdock + all wm probes. Revert to backup on any break.
