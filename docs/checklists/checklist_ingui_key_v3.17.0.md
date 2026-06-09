# Checklist — v3.17.0 In-GUI key entry (/key)

- [x] claude_set_key(k): write \EFI\amni\programs\claude.key via amni_efi_file_write (returns char count or -1)
- [x] frame() Claude trigger: detect "/key " prefix -> claude_set_key + append "[key saved: N chars...]" turn (hidden key) instead of API call
- [x] terminal `claude /key <value>` parity
- [x] Guardian council (5/5) + backup efi_main.c.v3.17.0.bak
- [x] build_all (clean, 664576 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live TERMINAL (scripts/qclaudekey.ps1): `claude /key skamnitest1717` -> "key saved to ...claude.key"; `claude hello there` -> api.anthropic.com TRUSTED -> "invalid x-api-key" (was "header is required" with no key = proves write+read+send)
- [x] Verify live GUI (scripts/qclaudetype.ps1 -Msg "/key skamnitest1717", build/ui_claudekeygui.png): typed /key -> "You: /key (hidden) / Claude: [key saved: 14 chars -> claude.key)...]" turn, NO API call (1 handshake = auto-greet only), key hidden in transcript
- [x] cleaned dummy test claude.key from build image (not staged)
- [x] changelog + arch-map + memory
- [x] version bump -> 3.17.0
- [x] refresh USB D:
- [x] commit + push origin/master
