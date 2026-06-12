# Checklist — v3.127.0: a program's piped output rendered in a console window

- [x] Scan: v3.126 PUTS is one line; a terminal renders a raw read() chunk (bytes + \n); pipe (case 22) + read/write exist
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_pipe_console_v3.127.md)
- [x] Back up revert target (backups/efi_syscalls.c.v3.127.bak)
- [x] efi_syscalls.c: refactor efi_wm_puts -> wm_pushline(append+scroll) + wm_render(clear+draw+composite) (behavior-identical); add efi_wm_write(id,fg,bg,buf,len) (split on \n -> wm_pushline each -> wm_render once) + AMNI_WM_WRITE ioctl 0x4157000B {id,fg,bg,buf_ptr,len}
- [x] wmpipe.c (present dark console; pipe(); write 8-line blob; read back; AMNI_WM_WRITE the bytes; assert pipe==0 && wl==rl==blen && 6 rows have glyphs) + build.sh recipe + build_all.sh staging
- [x] qwmpipe.ps1 (serial, port 55684) + qwmpipe_shot.ps1 (screendump, ports 55685/55686)
- [x] Build clean (kernel build_efi.sh; wmpipe built+staged)
- [x] VERIFIED `linux /wmpipe`: wmpipe-17 pipe-to-console-window rows=6 rl=40 + exit 0 (40 bytes traversed the pipe; 8 lines split + scrolled into the 6-line console)
- [x] SCREENSHOT delivered: console window reading L3cc/L4dd/L5ee/L6ff/L7gg/L8hh (L1/L2 scrolled off)
- [x] NO regression (single-probes): wmterm-17 (refactor behavior-identical); wmtext-17; wmclose-17; wmown-17; dupwrite-ok-17 (pipe path intact); node True/True; boot_smoke PASS
- [x] full qreg ALL-REG-PASS (True) + suite 5399/0 ALL GREEN
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.126.0 -> 3.127.0
- [ ] commit (NO coauthor trailer) + push origin/master
- [x] memory file updated (AMNI_WM_WRITE pipe->console data path)
