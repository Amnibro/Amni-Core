# Guardian Council — v3.13.0 GUI Claude chat app (GFX_APP_CLAUDE)

**Task:** A clickable desktop "Claude" app: icon + Start-menu entry + a window with a transcript + an "Ask Claude" button that calls the proven `claude_ask` over fail-closed TLS, rendering the assistant text or the 401. Built on v3.12.0's native C core.

## Architect
GFX_APP_CLAUDE=11, GFX_APP_COUNT 11->12. The icon_x/icon_y init is a loop over GFX_APP_COUNT (auto-positions the 12th icon); open_app default size 600x400 covers it. App state (gClaudeTranscript/gClaudePending/gClaudeAsked) is file-scope. The request runs in frame() (once per pending), never per-render — so a blocking ~1-2s claude_ask doesn't recur. **Approve.**

## Sentinel
Every per-app static array extended to 12 (titles/tbars/names/items/dots/icon_tips) — no buffer over-read. Verify the Start-menu Claude item (12th) opens the app (hit-test lockstep) AND the app reaches api.anthropic.com TRUSTED in serial + renders the 401 in the window. **Approve, demand both.**

## Scholar
claude_ask (v3.12, proven) is reused verbatim. render_app wraps the transcript to the window width (gfx_str mono) + draws the Ask button (gfx_button) + status. gfx_draw_icon gets a case 11 (orange chat bubble). The 401 "x-api-key header is required" rendering proves the full GUI->C->API->parse->render path. **Approve.**

## Engineer
Pure additive: new enum, globals, switch case, frame() trigger, click branch, array entries. Suite stays 5399/0 (no host logic). boot_smoke must stay green. Build clean at 661504 bytes. **Approve.**

## Pathfinder
"Claude on the OS" is now a clickable window, not a CLI — the UI pillar and the coding/north-star pillar united. One key (jsclaudecli.js setkey or claude.key) from a live answer in the window. **Approve.**

## Verdict
**5/5 APPROVE.** Shipped + verified: the GUI Claude app opens from the Start menu, reaches the real API over TRUSTED fail-closed TLS, renders the 401, key-ready. boot_smoke green.
