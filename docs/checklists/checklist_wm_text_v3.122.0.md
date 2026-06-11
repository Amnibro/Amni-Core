# Checklist — v3.122.0: text rendered in a window (a real app primitive)

- [x] Scan kgo_text (efi_main.c glyph renderer, 8x8 FONT8X8, draws into any buffer) + the WM g_wbuf surface store
- [x] Guardian council (docs/guardian_councils/guardian_council_wm_text_v3.122.md)
- [x] Back up revert targets (backups/{efi_main.c,efi_syscalls.c}.v3.122.bak)
- [x] efi_main.c: kgo_text un-static'd (linkable)
- [x] efi_syscalls.c: extern kgo_text + g_wmtext[128] + efi_wm_text(id,rx,ry,color,str) (bounded copy + kgo_text into g_wbuf[id], stride=w + wm_composite) + AMNI_WM_TEXT ioctl 0x41570007 {id,rx,ry,color,str_ptr}
- [x] wmtext.c (present 140x50 window; AMNI_WM_TEXT(id,8,8,white,"Amni 17"); readback count white glyph pixels >=20) + build.sh recipe + build_all.sh staging
- [x] qwmtext.ps1 (serial, port 55665) + qwmtext_shot.ps1 (screendump, port 55666/55667)
- [x] Build clean (kgo_text linked, no undefined); wmtext staged
- [x] VERIFIED `linux /wmtext`: wmtext-17 text-rendered-in-window + exit 0 (>=20 white glyph pixels in the window's text region)
- [x] SCREENSHOT delivered: window with readable "Amni 17" white text + focused orange title bar
- [x] NO regression: wmdrag True; node True/True (re-run -- first qnode False was a cold-compile/serial flake); boot_smoke PASS (kgo_text un-static is behavior-identical; compose unaffected)
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B; compose=kgo_text green)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.121.0 -> 3.122.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored)
