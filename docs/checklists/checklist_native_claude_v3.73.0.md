# Checklist — v3.73.0: minimal in-kernel compositor → FIRST GUI WINDOW 🪟

- [x] Guardian council (docs/guardian_councils/guardian_council_native_claude_v3.73.md)
- [x] Found GOP framebuffer (gG.fb/stride/w/h/is_bgr) + helpers (kgo_px/fill/text, amni_sub_pack_pixel) + dispatch pattern (seq(low,"pgwin"))
- [x] Backups → backups/efi_main.c.v3.73.0.bak
- [x] `compose` shell cmd: surface (400x260 BGRA: body + title-bar + 1px border) → clipped blit to gG.fb (centered) → kgo_text title → readback 3 coords → "compose-ok-17" + hex pixels
- [x] Clip every blit to W/H; gated cmd, NOT in autorun
- [x] qcompose.ps1 runner (send "compose", grep compose-ok-17 + readback)
- [x] VERIFIED: compose-ok-17, readback tb=0xFF285AC8/body=0xFF1E2230/border=0xFFD2D8E8 all match the surface (visually a window on USB boot)
- [x] No regression: suite 5399/0, boot_smoke PASS, qreg ALL-REG-PASS (final confirm pending), qrg recursive (unaffected)
- [x] Scoped: real Linux-client shm surface over the socket (multiprocess), window move/buttons, multiple windows, GPU accel
- [x] changelog + node_plan + arch-map + version 3.73
- [ ] commit + push origin master (surface FIRST GUI WINDOW loudly)
- [ ] ScheduleWakeup v3.74
