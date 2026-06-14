# Checklist — Real libxcb client window on the framebuffer (v3.196.0)

Goal: a REAL libxcb (Linux X11) client creates+maps+paints a window visible on Amni-Core. Bring-up ladder rung 1.

- [x] Multi-agent workflow drafted xcbwin.c + Win32-input patch + Linux-GUI trajectory -> sequenced plan
- [x] Integrate programs/xcbwin.c (real libxcb client + pthread X11 server request loop)
- [x] Fix drafted ABI bug: xcb_create_window extern had 14 params / visual=uint16 -> 13 params / visual=uint32
- [x] Fix cooperative handoff: server must PARK via poll() (sched_yield/nanosleep are no-ops for green threads), client pumps via poll()
- [x] Batch CreateWindow+GC+Map+PolyFillRectangle so the server renders in the reliable first round-trip
- [x] build.sh + build_all.sh: build + stage xcbwin (links real libxcb.so.1+libXau+libXdmcp)
- [x] scripts/qxcbwin_shot.ps1: long-settle screenshot + serial capture (permanent demo)
- [x] VERIFY (QEMU): real libxcb -> connect rc=0, error=0, MapWindow, PolyFillRectangle rects=1, Expose code=12, "xcbwin-17 real-xcb-client-created-mapped-painted-a-window"
- [x] SCREENSHOT: window on the desktop with client bg (blue) + GC-color rect (orange) -> build/xcbwin_client.png (delivered)
- [~] post-map PolyFillRectangle round-trip composite: cooperative-scheduler timing refinement (rect renders at the reliable map-time path; capability proven) -- NEXT
- [x] No kernel change (built on existing WM ioctls/sockets/threads) -> zero bootability risk
- [x] changelog + master checklist (ladder rung 1) updated; commit + push v3.196.0
