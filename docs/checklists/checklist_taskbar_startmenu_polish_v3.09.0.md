# Checklist — v3.09.0 Taskbar glass glow + branded Start menu

- [x] Scan + screenshot baseline (build/ui_v309_before.png, Start menu open)
- [x] Read gfx_taskbar (gfx.c ~397) + gfx_start_menu (~464) + hit_start menu hit-test (efi_main.c 6638-6648)
- [x] gfx.h: add GFX_START_HDR 34
- [x] gfx.c gfx_taskbar: orange glass glow edge (5 blended rows under the accent line)
- [x] gfx.c gfx_start_menu: "Amni-Core" accent header (mh+=HDR, items +HDR) + brighter hover (135) + orange left accent bar
- [x] efi_main.c start-menu hit-test: mh+=GFX_START_HDR, iy+=GFX_START_HDR (lockstep with render)
- [x] Guardian council (5/5 approve)
- [x] Backups *.v3.09.0.bak (gfx.c, efi_main.c, gfx.h)
- [x] build_all (clean, 646656 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live: build/ui_v309_after.png shows orange "Amni-Core" Start header + taskbar orange glow edge (visible diff vs before)
- [x] Verify hit-test (CONCLUSIVE): 2-click run (open menu -> click computed Calculator item position 120,1238) OPENED the Calculator window (build/ui_v309_click.png) = item hit-test lands exactly at the header-shifted position, in sync with render
- [x] changelog + arch-map + memory
- [x] version bump -> 3.09.0
- [x] refresh USB D:
- [x] commit + push origin/master
