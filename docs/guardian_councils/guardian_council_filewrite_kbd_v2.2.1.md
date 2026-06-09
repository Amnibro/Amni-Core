# Guardian Council — File-write truncation + robust keyboard dedup (v2.2.1)

Two booted-shell correctness bugs, both now reproducible AND verifiable thanks to the v2.2.0 serial console.

## Bug 1 — truncate-on-shrink (Sentinel)
Reproduced live: `write tf.txt aaaaaaaaaaaaaaaaaaaa` → `write tf.txt bbb` → `cat tf.txt` printed **`bbbaaaaaaaaaaaaaaaaa`**. `amni_efi_file_write` opened CREATE and wrote at position 0; EFI_FILE_PROTOCOL has no O_TRUNC, so the trailing 17 bytes survived. **Fix:** delete the existing file first (`delete_fn`), then create+write — a true truncating overwrite. `touch` (which called `amni_efi_file_write(...,"",0)`) would now wipe an existing file, so it gets a new non-truncating `amni_efi_file_create` (open CREATE, close). Verified: `cat` now prints just `bbb`; `touch existing` preserves content; `cp` still works.

## Bug 2 — keyboard dedup was unreliable (the big one)
v2.1.9's *timing* dedup ("drop same-key within 4 frames") passed "ll" by luck but **corrupted other repeats**: `keepme777` typed as `keEpme77` (an `e`→`E`, a `7` dropped). Verified by reproduction.

**Diagnosed by instrumentation** (logged the delivering protocol + caps per key), not guesswork:
- Every event is `src=2` (ConIn / `gIn`) with `caps=0`. So **ConIn itself double-delivers**, and caps lock is NOT involved.
- Only **letters** double, always **lowercase-then-UPPERCASE** (`a`→`A`). **Digits/symbols/space are delivered once** (`1`,`.`,`2` each appear once). The old timing-dedup was *wrongly* dropping legit digit repeats.

**Fix (Scholar/Architect):** the duplicate has an unmistakable signature — a **letter that is the same base but flipped case** as the immediately-preceding key (within 8 frames). Drop exactly that. Same-case repeats (`ee`,`ll`,`777`) never match; non-letters never match; a single-delivery keyboard (real hardware) produces no case-flipped pair so it's a no-op. Verified live: `keepme777` round-trips intact; `teest`/`tt` clean; `wine wincalc.exe`→`Sum=5050`; `ls`/`help`/`cat`/`cp`/`touch` all clean.

## Pathfinder — honesty
The ConIn double-delivery is a QEMU+OVMF artifact (real ConIn returns one key per press), so on the maintainer's real laptop the dedup should be a no-op and typing clean either way — but the case-flip rule is safe in BOTH worlds, unlike the old timing rule. Left for later (not firing today, caps stays 0): the caps-lock toggle reads bit 0x02 (= EFI LEFT_SHIFT) instead of the caps-lock state — would mis-case after a Shift press; and the diagnostic `ksrc` var is now dead (harmless). Backups: `efi_file.c.v2.2.0.bak`, `efi_file.h.v2.2.0.bak`, `efi_main.c.v2.2.0.bak`.
