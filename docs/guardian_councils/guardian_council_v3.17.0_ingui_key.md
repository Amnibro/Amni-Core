# Guardian Council — v3.17.0 In-GUI key entry (/key)

**Task:** Let the user set the Claude API key right in the Claude window (and terminal): typing `/key <value>` writes `\EFI\amni\programs\claude.key` and confirms, instead of calling the API. Makes the real-200 unlock a one-liner in the OS.

## Architect
`claude_set_key(k)` writes the key via amni_efi_file_write (the proven C write path). The frame() trigger detects a `/key ` prefix on gClaudePrompt before the API branch; the terminal `claude` command mirrors it. One helper, two entry points. **Approve.**

## Sentinel
Don't echo the secret: the transcript turn shows "You: /key (hidden)" not the key. Verify the saved key is actually used: after /key, a normal ask must send it -> 401 flips from "x-api-key header is required" to "invalid x-api-key". **Approve, demand the 401-flip proof.**

## Scholar
"/key " prefix (5 chars) then trim spaces -> the key. Write raw bytes (no newline; claude_ask trims \r\n\s anyway). Confirmation reports the char count. The key persists in claude.key (FAT image), read by claude_ask on the next request. **Approve.**

## Engineer
amni_efi_file_write(&gFiles,wpath,data,len) per notepad_save; wide path built like the lwp pattern. Pure additive; suite 5399/0; boot_smoke green. Don't ship the dummy test key (build_all regenerates build/efi_boot without it; USB gets only BOOTX64.EFI). **Approve.**

## Pathfinder
This removes the last friction to a live 200: the maintainer opens Claude, types /key sk-ant-..., and chats — no file fiddling. Fully self-contained Claude-on-the-OS. **Approve.**

## Verdict
**5/5 APPROVE.** Verified live: terminal `claude /key skamnitest1717` -> "key saved" -> `claude hello` -> TRUSTED -> "invalid x-api-key" (write+read+send); GUI typed `/key skamnitest1717` -> "[key saved: 14 chars -> claude.key]" turn, no API call, key hidden (build/ui_claudekeygui.png). boot_smoke green.
