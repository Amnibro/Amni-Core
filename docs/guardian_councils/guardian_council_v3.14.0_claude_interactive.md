# Guardian Council — v3.14.0 Interactive Claude app (typed prompt + multi-turn)

**Task:** Make the GUI Claude app a real chat — type your own prompt into an editable field, Enter/Ask sends it, and each turn appends "You: .../Claude: ..." to a scrolling transcript.

## Architect
Reuses the focused-window keyboard path: GFX_APP_CLAUDE added to `is_text` + an editing branch (printable->append gClaudePrompt, Backspace->delete, Enter->set gClaudePending). The frame() trigger now uses gClaudePrompt (fallback greeting) and `claude_chat_append` instead of overwriting. **Approve.**

## Sentinel
Multi-turn must not overflow: `claude_chat_append` trims the front when the 8192 transcript would overflow (keeps the tail). gClaudePrompt is bounds-checked (<510). Verify a TYPED prompt produces a distinct 2nd turn (not just the auto-greet). **Approve, demand the typed-turn proof.**

## Scholar
The prompt field renders "> <text>_" with a blinking caret (frame_cnt) above the Ask button; the transcript word-wraps and honors the \n between You:/Claude:. Each Enter triggers a real claude_ask over fail-closed TLS. **Approve.**

## Engineer
Pure additive (globals gClaudePrompt/Len, keyboard branch, claude_chat_append, field render, trigger rework). Used a col_t literal for the field bg (gTH_winbody isn't extern in efi_main.c). Suite 5399/0; boot_smoke green. **Approve.**

## Pathfinder
A type-and-send, multi-turn chat window makes Claude-on-the-OS feel real — the moment a key lands, it's a working Claude chat. Directly on the north star. **Approve.**

## Verdict
**5/5 APPROVE.** Verified live (scripts/qclaudetype.ps1, build/ui_claudetype.png): typed "hi from amni" -> Enter -> 2nd turn appended; 2 TRUSTED handshakes to api.anthropic.com; editable field + caret render. boot_smoke green.
