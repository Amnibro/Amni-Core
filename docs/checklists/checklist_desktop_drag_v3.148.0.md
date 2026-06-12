# Checklist — v3.148.0: drag a launched app's title bar to move it

- [x] Scan: v3.147 click-to-raise done; WM has an evdev drag state machine (wm_input + AMNI_WM_INJECT 0x41570006, proven by wmrealdrag); compose launch + inject-drag (no kernel change)
- [x] Guardian council (docs/guardian_councils/guardian_council_desktop_drag_v3.148.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.147)
- [x] deskdrag.c (cow2: launch menuapp 1 red@(200,200); yield to present; read old client (248,248)=red; inject EV_ABS X=220/Y=210 + BTN_LEFT press (grab title) + EV_ABS X=380/Y=330 + release; scan x300..540 y280..460 for the window's red -> found at new home; re-read old (248,248)=cleared; ok = launched + oldbefore red>=40 + new found + oldafter<=8) + build.sh recipe + build_all.sh staging
- [x] qdeskdrag.ps1 (serial, port 55784) + qdeskdrag_shot.ps1 (screendump, ports 55786/55788)
- [x] Build clean: build_all.sh (staged deskdrag) + fetch_node.sh
- [x] DEBUGGED: first fixed read point (406,366) missed (na=0) though the window moved (oa=0); switched to a SCAN -> found the window's red at (364,348), matching the predicted content corner (362,346) for window origin (360,320) [grab offset (20,10), pointer->(380,330)]
- [x] VERIFIED `linux cow2:/deskdrag`: app launched red@(200,200); title-bar drag via injected evdev moved it -> `deskdrag-17 dragged-app-window-by-titlebar ob=64 fx=364 fy=348 oa=00` + exit 0 (old client red before, window red found at (364,348) after, old cleared)
- [x] SCREENSHOT delivered: the Red window at its new dragged position (360,320), old spot empty
- [x] NO regression (pure userspace): qdeskfocus deskfocus-17, qwmrealdrag wm-real-evdev-drag-17, qdesktop desktop-17, qforkcow3exec, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.147.0 -> 3.148.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = drag via injected evdev events, verification scans for the new position) + pushed origin/master
- [x] memory file updated
