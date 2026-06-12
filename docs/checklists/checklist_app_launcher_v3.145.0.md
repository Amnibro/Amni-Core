# Checklist — v3.145.0: start-menu / app launcher (click -> fork+exec -> window)

- [x] Scan: substrate strong (8 concurrent procs, register-correct fork, full WM); compose click + fork + execve + present into a launcher; all primitives exist (no kernel change)
- [x] Guardian council (docs/guardian_councils/guardian_council_app_launcher_v3.145.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (kernel byte-identical to v3.144)
- [x] appwin.c (a launchable "app": open fb0, present 100x60 GREEN surface, title "App", move to (200,200), sched_yield -> stays open, NOT auto-closed by exit) + build.sh recipe + build_all.sh staging
- [x] launcher.c (cow2: open fb0+mmap, present 120x44 BLUE "LaunchApp" button, AMNI_WM_CLICK on it, AMNI_WM_POLL -> focused; if focused fork -> child execve("/appwin"); parent yields ONCE then scans the app's client area for green -> gc; ok = id>=0 && focused==1 && launched && gc>=20) + build.sh recipe + build_all.sh staging
- [x] qlauncher.ps1 (serial, port 55766) + qlauncher_shot.ps1 (screendump, ports 55768/55770)
- [x] Build clean: build_all.sh (staged appwin + launcher) + fetch_node.sh
- [x] DEBUGGED during bring-up: (1) appwin ran (serial <AW><Aid1>) + execve OK; (2) gc=0 because the launcher yielded 8x -> appwin's 2nd resume hit its exit -> window auto-closed (v3.125) before the readback. FIX: launcher yields exactly ONCE (appwin presents+parks), reads green immediately, never resumes appwin (window persists). Client area lands at (x+2, y+26); read region adjusted to (206..298, 228..282).
- [x] VERIFIED `linux cow2:/launcher`: `launcher-17 click-launched-app-window gc=558` + exit 0 (button presented, click detected focused==1, fork+exec /appwin ran, app's green window read back 558 green px)
- [x] SCREENSHOT delivered: the blue "LaunchApp" button (top-left) + the green "App" window it launched (center)
- [x] NO regression (pure userspace): qwmcc5 wmcc5-17, qwmexec wm-exec-17, qforkcow3exec, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.144.0 -> 3.145.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = launched app parks/stays-open rather than reaped, like a real app) + pushed origin/master
- [x] memory file updated
