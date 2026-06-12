# Checklist — v3.146.0: multi-app desktop (start menu, 3 buttons, 3 coexisting apps)

- [x] Scan: v3.145 launched 1 app from 1 button; extend to a start menu with several buttons launching different apps that coexist; all primitives exist (no kernel change)
- [x] Guardian council (docs/guardian_councils/guardian_council_multiapp_desktop_v3.146.md) — unanimous, one menu + cx-routed buttons + argv-parametrized app
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.145)
- [x] menuapp.c (asm _start captures rsp -> appmain(sp) reads argv[1]=1/2/3 -> red@(200,200)/green@(320,200)/blue@(200,310), titles Red/Green/Blue, present + move + INFINITE sched_yield = stays open) + build.sh recipe + build_all.sh staging
- [x] desktop.c (cow2: present 320x36 "StartMenu" bar; 3 buttons via AMNI_WM_CLICK at button x + AMNI_WM_POLL cx-band check; each in-band click fork+execs "/menuapp" with argv {menuapp,<sel>,0}; after 3 launches yield 16x; scan the 3 client areas for the 3 colors -> r,g,b; ok = menu + 3 launches + 3 colors>=10) + build.sh recipe + build_all.sh staging
- [x] qdesktop.ps1 (serial, port 55772) + qdesktop_shot.ps1 (screendump, ports 55774/55776)
- [x] Build clean: build_all.sh (staged menuapp + desktop) + fetch_node.sh
- [x] VERIFIED `linux cow2:/desktop` (FIRST try): three children forked (separate cr3 pid2/3/4), three cx-gated button clicks each fork+exec'd /menuapp with a distinct argv, three colored windows coexist -> `desktop-17 three-apps-launched-from-start-menu r=80 g=80 b=80` + exit 0 (80 px of each color read back at the 3 client areas)
- [x] SCREENSHOT delivered: the "StartMenu" bar + the Red, Green, Blue app windows all open at once
- [x] NO regression (pure userspace): qlauncher launcher-17, qwmcc5 wmcc5-17, qforkcow3exec, qwmexec wm-exec-17, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.145.0 -> 3.146.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = apps infinite-yield/stay-open like real apps; buttons are cx-routed regions of one menu window) + pushed origin/master
- [x] memory file updated
