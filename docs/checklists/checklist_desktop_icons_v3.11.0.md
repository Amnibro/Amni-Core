# Checklist — v3.11.0 Desktop icon polish

- [x] Read gfx_desktop (gfx.c ~301) + confirm icons use c->icon_x/icon_y[] (hit-test reads same arrays -> no move = no hit-test edit)
- [x] gfx.c gfx_desktop: label drop-shadow (dark +1,+1 then brighter text) + 2-layer orange hover glow + brighter tile border + hovered label -> white
- [x] No icon moved -> hit_icon unchanged
- [x] Guardian council (5/5 approve)
- [x] Backup gfx.c.v3.11.0.bak
- [x] build_all (clean, 647680 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live: build/ui_v311_after.png shows sharper/legible icon labels (drop-shadow, whiter text) + crisper tile borders vs prior; boot_smoke green. Refined/subtle (honest)
- [x] changelog + arch-map + memory
- [x] version bump -> 3.11.0
- [x] refresh USB D:
- [x] commit + push origin/master
- [x] ASSESS: UI pillar at diminishing visual returns (dramatic wins banked v3.08-v3.11). Propose GUI Claude chat app (UI + coding pillar) as next; default v3.12.0 to it
