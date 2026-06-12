# Checklist — v3.171.0: a bottom taskbar/dock showing all open windows (GUI pivot)

- [x] Scan: node-fork done-for-autonomous (14 rungs + design + prereqs); PIVOT to a fresh GUI advance (more fork probes = padding). The desktop has a minimized-only top taskbar (wmtask) but no full DOCK -> add a bottom dock showing ALL open windows
- [x] Guardian council (docs/guardian_councils/guardian_council_wmdock_v3.171.md) — unanimous, add a SEPARATE bottom dock, do NOT touch wm_taskbar (wmtask reads y8-30 top-left)
- [x] Back up efi_syscalls.c -> backups/efi_syscalls.c.v3.171.bak BEFORE editing (DONE)
- [x] efi_syscalls.c: new wm_dock(fb,stride,W,H) — 28px bottom strip (barc + top edge highlight) + a cell per USED window (focused=orange / minimized=dim / normal=gray) with its g_wtitle via kgo_text; called AFTER wm_taskbar in wm_composite (front) + amni_wm_blit (back). wm_taskbar (top minimized bar) UNCHANGED; no-op when no windows; no efi_main.c/render-loop edit (amni_wm_blit already called)
- [x] wmdock.c: present 3 titled windows (Term/Files/Editor); get W,H from ioctl 0x4600; sample bg=px(2,2); count bottom-row (y=H-14) pixels != bg (barpx); ok = 3 ids>=0 && barpx>=200; marker `wmdock-17 bottom-dock-3-windows barpx=NNNN`; PARK (while(1) nanosleep -- windows auto-close on exit) + build.sh + build_all.sh staging
- [x] qwmdock.ps1 (serial, port 55868) + qwmdock_shot.ps1 (screenshot, port 55870/55872)
- [x] Build clean: build_all.sh (BOOTX64.EFI 790528 bytes; EXIT=0) + fetch_node.sh
- [x] VERIFIED `linux /wmdock`: `wmdock-17 bottom-dock-3-windows barpx=1916` + RESULT True (the dock bar spans the bottom -- 1916 non-bg pixels in that row)
- [x] SCREENSHOT delivered to the maintainer (build/wmdock.png 1920x1440): the bottom dock with 3 window cells [Term/Files/Editor], focused highlighted
- [x] NO regression (KERNEL/compositor change, additive; verify broad): qwmtask wm-task-17 (top taskbar UNCHANGED) + qdesktop + qwmcc all True
- [x] full qreg ALL-REG-PASS + suite 5399/0 ALL GREEN (node True/True, clean -- ESP untouched during qreg)
- [x] CHANGELOG + arch-map updated
- [x] VERSION bump 3.170.0 -> 3.171.0 (changelog header; OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = a real bottom taskbar/dock showing all open windows -- a GUI pivot off the completed fork frontier; wm_taskbar untouched) + pushed origin/master
- [x] memory file updated
