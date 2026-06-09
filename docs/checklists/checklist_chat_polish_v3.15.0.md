# Checklist — v3.15.0 Claude chat polish (auto-scroll + Clear)

- [x] render_app GFX_APP_CLAUDE: auto-scroll (count total wrapped lines, render last maxrows, skip=total-maxrows)
- [x] render_app: "Clear" gfx_button next to "Ask Claude" (clrx=abx+116) + dynamic hint
- [x] click handler GFX_APP_CLAUDE: Clear hit-test (clw->x+128,70x24) -> reset transcript + gClaudeAsked + gClaudePrompt (lockstep with render)
- [x] Guardian council (5/5) + backup efi_main.c.v3.15.0.bak
- [x] build_all (clean, 663040 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, scripts/qclaudescroll.ps1): opened Claude app, clicked Ask 8x -> 9-turn transcript; build/ui_claudescroll.png shows the LATEST ~7 turns with newest at bottom (auto-scroll; earliest scrolled off) + Clear button; clicked Clear -> build/ui_claudecleared.png shows "Cleared. Type a message..." (Clear hit-test lands); 9 TRUSTED handshakes to api.anthropic.com
- [x] changelog + arch-map + memory
- [x] version bump -> 3.15.0
- [x] refresh USB D:
- [x] commit + push origin/master
- [x] Claude chat app feature-complete; next-direction proposed in wrap-up (real-key 200 = the maintainer's unlock)
