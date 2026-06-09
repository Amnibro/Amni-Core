# Checklist — v3.12.0 Native C Claude client (claude_ask + `claude` command)

- [x] Scan app framework + file-read/HTTPS/dns infra + command dispatch
- [x] efi_main.c: pure helpers claude_json_escape / claude_build_body / claude_find / claude_extract
- [x] efi_main.c: claude_ask(prompt,out,cap) -- read claude.key (C), DNS api.anthropic.com, build body+xhdr, amni_net_https_req require_trust=1, extract text/error
- [x] efi_main.c: `claude <prompt>` terminal command (default prompt if none; gNetUp guard)
- [x] docs/claude_app_plan.md scopes the GUI window (GFX_APP_CLAUDE) for v3.13.0
- [x] Guardian council (5/5 approve)
- [x] Backup efi_main.c.v3.12.0.bak
- [x] build_all (clean, 651264 bytes)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, scripts/qclaude_cmd.ps1): dhcp + dns server 10.0.2.3 + `claude hello from amni-core` -> [dns] api.anthropic.com -> 160.79.104.10 -> [tls] chain=3 -> TRUSTED (chain verified to embedded root) -> claude(401) "x-api-key header is required" (claude_extract pulled error.message). Native C path (no JS), fail-closed, key-ready
- [x] changelog + arch-map + memory
- [x] version bump -> 3.12.0
- [x] refresh USB D:
- [x] commit + push origin/master
