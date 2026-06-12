# Checklist — v3.147.0: interactive desktop (click a launched app to raise it)

- [x] Scan: v3.146 launched coexisting apps but passive; WM already raises on click (efi_wm_click z=g_wz++); compose overlapping launch + click-to-raise (no kernel change)
- [x] Guardian council (docs/guardian_councils/guardian_council_desktop_focus_v3.147.md) — unanimous, pure userspace
- [x] No kernel edit -> verified `git status src/kernel include` clean (byte-identical to v3.146)
- [x] menuapp.c: added a 4th argv selector (sel==4 -> gold 0xFFD0C030 @ (250,240), title "Gold"); selectors 1/2/3 BYTE-UNCHANGED (qdesktop stays green) + already in build.sh/build_all.sh
- [x] deskfocus.c (cow2: launch menuapp 1 red@(200,200) + menuapp 4 gold@(250,240, overlapping); yield 14x; read overlap (268,272)=red [app1 presents last -> on top]; AMNI_WM_CLICK at (330,300)=gold's exposed corner -> gold raises; read overlap=gold; ok = both launched + before red>=40 + after gold>=40) + build.sh recipe + build_all.sh staging
- [x] qdeskfocus.ps1 (serial, port 55778) + qdeskfocus_shot.ps1 (screendump, ports 55780/55782)
- [x] Build clean: build_all.sh (staged menuapp + deskfocus) + fetch_node.sh
- [x] DEBUGGED: first run bef=000 aft=064 -> red was already on top (RR runs the 2nd-forked child first, so the 1st-forked red presents LAST -> on top). FIX: click the BACK (gold) window's exposed corner (330,300) instead of red; before=red, after=gold.
- [x] VERIFIED `linux cow2:/deskfocus`: two overlapping apps (cr3 pid2/3); overlap red before; click gold's exposed corner -> gold raises -> overlap gold -> `deskfocus-17 click-raised-back-window-to-front bef=064 aft=064` + exit 0
- [x] SCREENSHOT delivered: Red and Gold overlapping, Gold raised to the front (gold over red in the overlap)
- [x] NO regression (pure userspace): qdesktop desktop-17, qlauncher launcher-17 (1st-run flake -> re-ran True), qwmcc5, qforkcow3exec, qnode True/True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.146.0 -> 3.147.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = stacking order is the scheduler's deterministic RR so the test clicks the back window) + pushed origin/master
- [x] memory file updated
