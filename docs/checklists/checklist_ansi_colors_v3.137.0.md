# Checklist — v3.137.0: ANSI escape parsing (a real program's colors)

- [x] Scan: efi_wm_write feeds real-program stdout into the console (v3.134); per-line color (v3.136); missing = parse ANSI SGR escapes
- [x] Guardian council (docs/guardian_councils/guardian_council_ansi_colors_v3.137.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.137.bak from committed v3.136)
- [x] efi_syscalls.c: ansi_col(c) (30-37 fg + default white); efi_wm_write parses ESC[...m SGR -> strips the sequence, maps the color param (0/39 reset, 30-37 fg, ;-separated multi-param) to cur color; accumulates non-escape chars into g_ansiln[80]; pushes each line via wm_pushline(cur) (still WRAPS); plain text unchanged
- [x] ansiout.c (ET_EXEC: writes "\033[31mERR\n\033[32mOK\n\033[34mINFO\n" to fd 1) + build.sh recipe + build_all.sh staging
- [x] wmansi.c (cow2: present console; pipe; fork; child dup2(pf[1],1)+execve("/ansiout"); parent wait4+read+AMNI_WM_WRITE; bandc per row exact color; marker via fd 2) + build.sh recipe + build_all.sh staging
- [x] qwmansi.ps1 (serial cow2:/wmansi, port 55724) + qwmansi_shot.ps1 (screendump, ports 55725/55726)
- [x] Build clean (kernel build_efi.sh; ansiout+wmansi built+staged)
- [x] VERIFIED `linux cow2:/wmansi`: wmansi-17 real-program-ansi-colors r=61 g=33 b=26 + exit 0 (real program emits ANSI; console parses + renders ERR red, OK green, INFO blue)
- [x] SCREENSHOT delivered: console with ERR (red), OK (green), INFO (blue) + blue cursor
- [x] NO regression (single-probes): boot PASS; wmpipe-17, wmwrap-17, wmstream-17, wmexec-17 (re-run; 1st False = busybox-exec timing flake), wmtwo-17, wmcolor-17 (all WRITE/console consoles behavior-identical for plain text)
- [x] full qreg ALL-REG-PASS (True, clean 1132B solo run) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.136.0 -> 3.137.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (ANSI SGR parser in efi_wm_write)
