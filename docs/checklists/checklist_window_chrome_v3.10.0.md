# Checklist — v3.10.0 Elevated window focus + chrome polish

- [x] Scan + screenshot baseline (build/ui_v310_before.png)
- [x] Read gfx_win_draw (gfx.c ~551-577)
- [x] gfx.c gfx_win_draw: title-bar gradient sheen (gfx_grad_v over the flat fill)
- [x] gfx.c gfx_win_draw: elevated double focus ring (R+1 bright blend 120 + R+2 soft blend 45)
- [x] gfx.c gfx_win_draw: min/max/close button hover glow (close->brighter red, min/max->orange tint)
- [x] No clickable element moved (button rects unchanged) -> no hit-test edit
- [x] Guardian council (5/5 approve)
- [x] Backup gfx.c.v3.10.0.bak
- [x] build_all (clean, 647680 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live: build/ui_v310_after.png shows the focused Terminal with a brighter/warmer orange double focus ring (more elevated) + subtle gradient title sheen vs ui_v310_before.png. Refined/subtle polish (honest). Buttons unmoved -> hit-tests intact; hover glow shows on mouse-over (not in the centered-cursor static shot)
- [x] changelog + arch-map + memory
- [x] version bump -> 3.10.0
- [x] refresh USB D:
- [x] commit + push origin/master
