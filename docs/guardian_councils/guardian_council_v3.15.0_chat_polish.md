# Guardian Council — v3.15.0 Claude chat polish (auto-scroll + Clear)

**Task:** Finish the Claude chat for real use — auto-scroll the transcript so the newest turn is always visible, and a Clear button to reset the conversation.

## Architect
Auto-scroll = a two-pass render: count total wrapped lines (same wrap rule), then draw only the last `maxrows` (skip = total-maxrows). Clear = a second gfx_button next to Ask, resetting gClaudeTranscript. Both pure render + a click branch. **Approve.**

## Sentinel
The Clear button is a new clickable element — its hit-test (clw->x+128) must match the render (abx+116=w->x+128) exactly. Verify by clicking it and seeing the cleared state. Verify auto-scroll by overflowing the transcript (many turns) and confirming the newest is at the bottom + earliest gone. **Approve, demand both PNGs.**

## Scholar
Wrap is deterministic (maxc=(w->w-28)/8, break on \n or maxc). The line-count pass and the draw pass use identical wrap logic so `skip` lines up. Clear resets transcript + gClaudeAsked + gClaudePrompt. **Approve.**

## Engineer
Pure efi_main.c render + click; col_t literals (gTH_* not extern). Suite 5399/0; boot_smoke green; build 663040. **Approve.**

## Pathfinder
Auto-scroll + Clear make the chat usable for real multi-turn conversations — the app is feature-complete. The remaining unlock is a real key (the maintainer) for a 200. **Approve.**

## Verdict
**5/5 APPROVE.** Verified live (scripts/qclaudescroll.ps1): 9-turn transcript auto-scrolled (newest at bottom, build/ui_claudescroll.png) + Clear reset it (build/ui_claudecleared.png); 9 TRUSTED handshakes; boot_smoke green.
