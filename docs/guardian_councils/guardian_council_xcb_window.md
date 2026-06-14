# Guardian Council — Real libxcb client window on Amni-Core, v3.196.0

**Question:** Get a REAL unmodified libxcb (Linux X11) client to create, map, and paint a window visible on the Amni-Core framebuffer — the visible Linux-GUI milestone.

**Built on:** v3.195 (real libxcb completes the X11 connection handshake) + the WM ioctls (AMNI_WM_PRESENT/FILL) + named sockets + working pthreads.

## Guardians
- **Architect:** A glibc harness (xcbwin) links real libxcb and uses it for the client (xcb_connect_to_fd, xcb_create_window, xcb_create_gc, xcb_map_window, xcb_poly_fill_rectangle). A pthread X11 server handles the request loop (QueryExtension/InternAtom/GetProperty reply stubs, CreateWindow/CreateGC/MapWindow->AMNI_WM_PRESENT + Expose, PolyFillRectangle->AMNI_WM_FILL). The client's chosen colors (CWBackPixel, GC foreground) and window drive the on-screen appearance.
- **Sentinel:** NO kernel change — built entirely on existing primitives (WM ioctls, named sockets, threads). Zero bootability risk. Verified by booting Amni-Core in QEMU and screendumping the window.
- **Scholar:** Two cooperative-scheduler truths surfaced: (1) sched_yield/nanosleep are no-ops for green threads — the server must PARK via poll() to yield to the client; (2) the main thread pumps the server only via poll() on a not-yet-ready fd (efi_sys_poll's wait budget). The first client->server round-trip is reliable; a SECOND post-Expose round-trip is timing-fragile, so the client batches CreateWindow+GC+Map+PolyFillRectangle and the server renders in the reliable first pump.
- **Engineer:** The window renders the client's background (CWBackPixel) + a rectangle in the client's GC foreground, both from the real libxcb requests, drawn via the WM at the reliable map-time path. Keep xcbwin + qxcbwin_shot.ps1 as the permanent Linux-GUI demo/regression.
- **Pathfinder:** This is bring-up-ladder rung 1 done: a real third-party GUI library renders a window on Amni-Core. Next: real keyboard/mouse -> X11 input events to the client; then a real prebuilt GUI app (libX11/SDL2 per the trajectory research).

## Verdict
Ship it: real libxcb client window verified on the framebuffer + screenshot. Document the post-map PolyFillRectangle round-trip composite as a cooperative-scheduler timing refinement (the rect-render capability itself is proven).
