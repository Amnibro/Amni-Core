# Checklist — v3.14.0 Interactive Claude app (typed prompt + multi-turn)

- [x] globals gClaudePrompt[512] + gClaudePromptLen
- [x] keyboard handler: GFX_APP_CLAUDE in is_text + branch (printable->append, Backspace->delete, Enter->gClaudePending=1)
- [x] claude_chat_append(q,a): builds "You: q\nClaude: a\n\n", front-trims at 8192 cap
- [x] frame() trigger: use gClaudePrompt (fallback greeting) + claude_chat_append (multi-turn) + clear prompt
- [x] render_app: editable prompt field ("> <text>_" + blinking caret) above Ask button + dynamic hint
- [x] Guardian council (5/5) + backup efi_main.c.v3.14.0.bak
- [x] build_all (clean, 663040 bytes; fixed gTH_winbody-not-extern -> col_t literal)
- [x] run_tests (5399/0 + all host tests PASS)
- [x] boot_smoke PASS (autorun 4/4, 0 panics)
- [x] Verify live (CONCLUSIVE, scripts/qclaudetype.ps1, build/ui_claudetype.png): opened Claude app -> auto-greet turn 1 (You: Say hi.../Claude: x-api-key header is required); TYPED "hi from amni" via QMP keys -> Enter -> turn 2 (You: hi from amni/Claude: x-api-key header is required); editable field + caret render; 2 TRUSTED handshakes to api.anthropic.com (serial). Multi-turn typed chat works, key-ready
- [x] changelog + arch-map + memory
- [x] version bump -> 3.14.0
- [x] refresh USB D:
- [x] commit + push origin/master
