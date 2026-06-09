# Checklist — v3.07.0 A real in-OS Claude client

- [x] Scan architecture-map + ROADMAP; confirm file read/write path (std.open w/r -> \EFI\amni\programs\)
- [x] programs/jsclaudecli.js (prompt from argv; read key from claude.key; claudeReq over fail-closed; render 200 assistant text / 401 clean msg; setkey subcommand)
- [x] scripts/qclaudecli_js.ps1 (one VM boot: no-key request -> setkey -> key-read+send request)
- [x] Add jsclaudecli.js to build_all.sh curated list
- [x] Guardian council (5/5 approve)
- [x] Backup build_all.sh.v3.07.0.bak
- [x] build_all (clean, kernel unchanged 644096 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, one VM boot): no-key -> key: NONE + api.anthropic.com chain=3 TRUSTED + claude(401) "x-api-key header is required" + clean drop-a-key msg; setkey -> key written to claude.key (26 chars); key-read+send -> key: loaded from claude.key (26 chars) + claude(401) "invalid x-api-key". TWO DIFFERENT 401s ("header is required" vs "invalid x-api-key") = the key file was read + the key was sent + Claude evaluated it = full pipeline proven, key-ready
- [x] changelog + arch-map + memory
- [x] version bump -> 3.07.0
- [x] refresh USB D:
- [x] commit + push origin/master
- [x] surface to the maintainer: drop a real key (setkey) or wire subscription OAuth = live 200; propose next pillar (UI/UX or Node arc)
