# GUI "Claude chat" app — plan

## v3.12.0 (this iter): the native C core + a terminal command
- `claude_ask(prompt, out, cap)` in efi_main.c: reads `\EFI\amni\programs\claude.key` (C), DNS-resolves api.anthropic.com, builds the Claude JSON body + `x-api-key`/`anthropic-version`/`content-type` headers, calls `amni_net_https_req(...require_trust=1...)`, extracts the assistant text (`"text":"`) or `error.message` (`"message":"`). Pure helpers: `claude_json_escape`, `claude_build_body`, `claude_find`, `claude_extract`.
- Native `claude <prompt>` terminal command → `claude_ask` → prints the result. No JS — the kernel's own C HTTPS stack.
- Verified live: `dhcp` + `dns server 10.0.2.3` + `claude ...` → 401 authentication_error (no key) over a TRUSTED api.anthropic.com connection = the C-native Claude path works, key-ready.

## NEXT iter (v3.13.0): the GUI window (GFX_APP_CLAUDE)
Touch points (do carefully, in lockstep):
1. `gfx.h`: `#define GFX_APP_CLAUDE 11`, bump `GFX_APP_COUNT` 11→12.
2. Extend ALL per-app arrays to 12 entries (else buffer over-read): `gfx_desktop` `names[]`, `gfx_start_menu` `items[]` + `dots[]`, `frame()` `icon_tips[]`.
3. `open_app` case GFX_APP_CLAUDE: window ~620x440 titled "Claude"; init transcript state.
4. `render_app` case GFX_APP_CLAUDE: draw a scrolling transcript area (word-wrapped via gfx_str_ui) + a prompt line + an "Ask" button (gfx_button).
5. App state: `static char gClaudeTranscript[8192]; static int gClaudePending;`. On open set pending; in `frame()` (NOT every render) when pending && the Claude window is focused → call `claude_ask` ONCE (it blocks ~1-2s; acceptable for a one-shot), store result, clear pending.
6. Click handler: "Ask" button → set pending (re-ask). Live keyboard text-entry into the prompt field (route kb to the focused Claude window's input buffer) — can be a further follow-up; first version can auto-send a fixed greeting.
7. Verify: open the Claude app from the Start menu (after dhcp/dns) → window renders the transcript + the 401/answer; serial shows api.anthropic.com TRUSTED. Update hit_icon / start-menu hit-test for the 12th app + verify an injected click opens it.

## Risk notes
- `amni_net_https_req` is synchronous (pumps the net loop with stall_ms) — call it once on a trigger, never per-frame; the GUI briefly blocks during the request (fine for one-shot).
- Bumping GFX_APP_COUNT ripples through the icon column + Start menu; keep all arrays sized 12.
