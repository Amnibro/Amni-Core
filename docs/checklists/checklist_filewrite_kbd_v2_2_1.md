# Checklist — File-write truncation + robust keyboard dedup (v2.2.1) — COMPLETE

- [x] Backups: efi_file.c/.h.v2.2.0.bak, efi_main.c.v2.2.0.bak
- [x] Reproduced truncate-on-shrink: write long -> write short -> cat -> "bbbaaaa..." stale tail
- [x] Fix amni_efi_file_write: delete existing (delete_fn) then create+write = true truncation
- [x] Add amni_efi_file_create (non-truncating, open CREATE+close) + prototype; touch uses it
- [x] Verified: cat -> "bbb" (no tail); touch existing preserves content; cp works
- [x] Reproduced keyboard corruption: keepme777 -> keEpme77 (timing-dedup unreliable)
- [x] Instrumented read path (src + caps) -> ConIn (src=2) double-delivers letters lowercase->UPPERCASE; digits/symbols single; caps=0
- [x] Replaced timing-dedup with case-flip dedup (drop letter = same base + flipped case as prev, within 8 frames)
- [x] Verified: keepme777 round-trips; teest/tt clean; wine wincalc.exe -> Sum=5050; ls/help/cat/cp/touch clean
- [x] Build EFI clean; boot_smoke PASS (filesystem mounted, autorun 4 ran, 0 panics)
- [x] Full suite 5399/0; focused tests PASS
- [x] changelog v2.2.1 + architecture-map + version bump
- [ ] Refresh USB D: if present
- [ ] Later (not firing today): caps-lock toggle reads bit 0x02 (LEFT_SHIFT) not caps state; remove dead ksrc instrumentation var
