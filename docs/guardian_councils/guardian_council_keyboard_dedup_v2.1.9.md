# Guardian Council — Keyboard double-input fix (v2.1.9)

**Problem (found via boot_exec_test):** typing into the shell doubled every character — "wine wincalc.exe" reached the terminal as "wWiInNee wWiInNccaAllcc.eExXee" and failed. Root cause: UEFI ConIn (`gIn`) and ConInEx (`gInEx`) are separate protocols over the same keyboard, and in OVMF each physical press is delivered by both — consistently ~3 frames apart, often with mismatched case (the second event uppercased).

## Investigation (Engineer) — measured, not guessed
Tagged the serial KEY log with frame number + source. Findings, each from a boot run:
- `kb_poll` (the i8042 path) delivers **nothing** in QEMU; every key came from the ConIn family.
- Duplicate is **exactly 3 frames** after the original; distinct keypresses are **6 frames** apart (at the sendkey cadence).
- Dedup attempts keyed on *kb_poll* then on *ConInEx* both failed → the double is ConIn-vs-ConIn(family); the source-specific approaches couldn't catch it.

## The fix (Architect + Pathfinder)
A source-agnostic guard at the dispatch point: drop a **non-repeat** key that matches the **last accepted** key (same scancode + case-folded char) within **4 frames**.
- Catches the 3-frame duplicate regardless of which protocol double-delivers.
- Distinct keystrokes (>=5–6 frames apart, including repeated letters like "ll") are untouched; held-key auto-repeat is flagged and excluded.
- A single-source keyboard (real USB laptop: ConIn only, one event per press) is effectively a no-op — it only ever drops a same-key within 66 ms, which normal typing never produces.

## Sentinel — verified both directions, on the real boot path
- `wine wincalc.exe` typed into the terminal → clean single chars → **"Sum = 5050"**. PASS.
- `run hello.elf` typed → file found and executed; **"Hello from Amni-Core" appears 2×** (autorun + typed) → the **"ll" survived** the dedup; reconstructed typed chars = exactly "run hello.elf".
- Boot smoke still PASS (filesystem mounted, autorun 4 ran, 0 panics); full suite 5399/0.

## Scope note
The F-key scancode oddity (QEMU `sendkey f1` arrives as EFI scancode 0x05) was an artifact of the test harness, not the OS — `kb_poll` maps F1→0x0B correctly, and on real hardware autorun already opens the terminal, so it's not user-facing. Left as-is. Honest residual: the 4-frame window is a heuristic tuned to the observed OVMF timing; if real hardware doubles at a very different cadence we revisit with real-keyboard data (the only kind that can confirm it).
