# Checklist — v3.08.0 Amni-orange premium UI refresh

- [x] Scan architecture-map + ROADMAP; screenshot baseline (build/ui_before.png)
- [x] Read render code: gfx.c (theme vars, gfx_win_draw), efi_main.c (render_bg, frame, background cmd)
- [x] gfx.c: default theme accent -> Amni orange (255,140,40) + warm-dark tbA/tbB/title/winborder (init globals + gfx_set_theme id==0)
- [x] gfx.c gfx_win_draw: title-bar top bevel highlight + bottom depth separator
- [x] efi_main.c render_bg default: premium dark gradient + orange radial glow (was blue)
- [x] efi_main.c: boot default gWallpaperMode 0 -> 11 (premium gradient; waves preserved at mode 0)
- [x] efi_main.c background cmd: amni/premium/aurora -> mode 11 + usage text
- [x] Guardian council (5/5 approve)
- [x] Backups *.v3.08.0.bak (gfx.c, efi_main.c)
- [x] build_all (clean, 645632 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE): build/ui_after.png shows orange "Amni" start button (was blue), premium dark+orange-glow wallpaper (waves gone), warm-dark title bar + depth separator, orange focus glow; START MENU OPENED from injected click = click map intact. Clear visible diff vs build/ui_before.png
- [x] changelog + arch-map + memory
- [x] version bump -> 3.08.0
- [x] refresh USB D:
- [x] commit + push origin/master
