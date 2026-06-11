# Guardian Council — v3.118.0: WM z-order compositing + raise-on-click + move/drag — a real little desktop

Question: v3.117 routed clicks but drew windows naively (overlapping windows overwrote each other; no z-order/clipping). Make the WM composite correctly (back-to-front, clipped) and add raise + move so windows layer and can be dragged.

## Architect
Give each window a z-order (a monotonic counter g_wz++) and STORE its surface pixels in the kernel (per-window g_wbuf) so the WM can recomposite without the client. A single `wm_composite()` clears the screen to a desktop background and redraws every window back-to-front (lowest z first) with per-window clipping (each window draws only within its own rect; higher-z windows draw over lower) — correct layering, no artifacts. efi_wm_present copies the surface + composites. efi_wm_click raises the hit window (z=g_wz++) + recomposites. New `AMNI_WM_MOVE` ioctl (0x41570004 {id,nx,ny}) re-places + recomposites (the old position clears to background — a clean move).

## Sentinel
The window draw is now fully clipped to the framebuffer and topmost-correct. The per-window surface store is a bounded static pool (g_wbuf[8][160*120] ≈ 614 KB). wm_composite is a full repaint (clear + back-to-front) — O(screen + windows), fine for occasional WM ops. The hit-test now picks the highest-z window covering the point (true topmost). Additive: efi_wm_present's signature is unchanged from v3.117 (its caller untouched); only a new MOVE ioctl. VERIFY node + boot + fbtest + inputtest + compose + forkcow3win + wmclick (both use efi_wm_present, now via composite) + the fork probes stay green.

## Scholar
The probe `linux /wmdrag`: present A (GREEN) + B (RED), overlapping (B on top). Read the overlap pixel → not green (B on top). Click A in its exposed area → A raised → read the overlap pixel → now GREEN (A came to front, correctly layered). Move B to (220,160) → read B's surface at the new pos → RED; read B's old area → no longer red (cleared to desktop bg). `wmdrag-17 z-order-raise+move-recomposited` + exit 0. A screendump shows the GREEN window focused on top + the RED window moved to the lower-right on a dark desktop — delivered.

## Engineer
efi_syscalls.c: g_wbuf per-window surface store + g_wz z-counter + z field in g_wins; wm_draw_one (clipped window blit from g_wbuf) + wm_composite (clear bg + back-to-front) replacing the old wm_titlebar/direct-draw; efi_wm_present (store surface + composite); efi_wm_click (raise + composite); efi_wm_move + the 0x41570004 ioctl. wmdrag.c (present 2 + raise + move + readback-verify) + build.sh + build_all.sh staging + qwmdrag.ps1 + qwmdrag_shot.ps1.

## Pathfinder
This is a real little desktop: windows that stack in the right order, come to front when clicked, and move around — composited onto a desktop background. The v3.117 honest z-order limitation is closed. Combined with the concurrent-process + windowing + input arc, Amni-Core has the spine of a usable WM. Next: route REAL evdev pointer events (drag = press+motion+release) through this, then a redrawing app event loop, then the node child_process bridge toward Electron.

## Decision
UNANIMOUS: ship WM z-order + raise + move. VERIFIED `wmdrag-17 z-order-raise+move-recomposited` + exit 0 (overlap pixel RED→GREEN on raise; B's surface at the new pos, old pos cleared) + a layered-desktop screenshot delivered. The v3.117 z-order limitation is fixed. NO regression (wmclick True, forkcow3win True, node True/True, boot PASS, qreg ALL-REG-PASS). Shipped v3.118.0.
