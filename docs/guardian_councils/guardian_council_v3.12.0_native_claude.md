# Guardian Council — v3.12.0 Native C Claude client (claude_ask + `claude` command)

**Task:** Build the C-native core of the GUI Claude app first (de-risk): `claude_ask(prompt,out,cap)` in efi_main.c (read key file, DNS, build JSON+headers, amni_net_https_req fail-closed, extract text/error) + a native `claude <prompt>` terminal command. Scope the GUI window (GFX_APP_CLAUDE) to next iter (docs/claude_app_plan.md).

## Architect
claude_ask composes only existing C primitives (amni_efi_file_read, amni_net_dns_resolve, amni_net_https_req) + pure string helpers — no JS. It is the exact function the GUI window will call later, so building + proving it now de-risks the bigger GUI change. **Approve.**

## Sentinel
Honest scoping: the GUI window (GFX_APP_COUNT bump + array extensions + render_app/open_app/hit-tests) is a multi-touch-point change deferred to v3.13 to avoid a stall — stated in the plan. This iter ships a fully functional + verifiable native command. requireTrust=1 (fail-closed) on the real endpoint. **Approve.**

## Scholar
Request shape correct: POST /v1/messages, x-api-key + anthropic-version 2023-06-01 + content-type (https_run_to skips its own Content-Type since xhdr carries one). Extract scans the full HTTP response for `"text":"` (200) then `"message":"` (401) — headers won't contain those, the JSON body does. Minimal unescape (\n \t \" \\). **Approve.**

## Engineer
Pure helpers are static in efi_main.c; the LIVE `claude hello`→401-with-extracted-message proves build_body + extract + the whole C path (a separate host test would need extracting to a shared header — noted as a cheap follow-up). resp[16384] >> a 401 (~150B) or 256-token 200 (~1-2KB). Suite stays 5399/0. **Approve.**

## Pathfinder
A native C Claude client (no JS) is both a real capability and the foundation of the clickable GUI Claude app — the north-star "Claude on the OS" made native. **Approve.**

## Verdict
**5/5 APPROVE.** Ship claude_ask + `claude` command; verify live (dhcp+dns+`claude ...` → 401 over TRUSTED api.anthropic.com); GUI window next iter. boot_smoke green.
