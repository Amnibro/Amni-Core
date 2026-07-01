# Checklist — Wine ntdll.so load regression (v3.526)

Goal: restore real wine64 progress toward a Windows GUI app. The v3.525 build regressed:
the FIRST wine64 instance dies at `could not load ntdll.so: (null)` — far earlier than the
changelog (handshake/wineserver/PPVM) claims. Suspect: per-process VM (v3.518–525) `amni_cr3_is_ppvm()`
misdetecting the original CR3 as ppvm, routing the first instance's mmaps through the ppvm bump
allocator and breaking ld.so/dlopen.

## Steps
- [x] Verify build compiles at v3.525 (clean, 2 warns)
- [x] Reproduce: boot gated wine test, capture serial → dies at "could not load ntdll.so"
- [x] Confirm path resolution is fine (readlink /proc/self/exe → /usr/bin/wine64)
- [x] Instrument mmap: print `amni_cr3_is_ppvm()` + PDPT[1] for first instance (PROBE)
- [x] Root-cause CONFIRMED: first instance misdetected as ppvm. Probe showed `ppvm=1
      pdpt1=0x3f804003` (present PD, no 0x80 huge bit). qemu64 lacks pdpe1gb → OVMF maps
      1-2GB with 2MB pages → heuristic wrongly flags original CR3 → mmaps take ppvm bump
      path → `amni_map_high` fails into identity huge-pages → ntdll.so mmap FAIL.
- [x] Fix: CR3 registry (amni_ppvm_cr3_register in amni_new_user_cr3; amni_cr3_is_ppvm =
      membership test). Boot CR3 never registered.
- [x] Verify: wine64 loads ntdll.so + progresses (clean gated boot, no debug: "could not
      load ntdll" ABSENT, 7KB→203KB serial, runs into the mmap/munmap reservation walk)
- [x] 2nd-instance ppvm path preserved: registry keyed on CR3 value (the genuine fresh
      CR3s ARE registered); boot CR3 never registered. No cross-contamination (v3.524 bug
      also resolved — no sticky global).
- [x] Removed probes; default boot GREEN (Boot complete + AUTORUN done + WIN-GUI window,
      no #GP/#PF/#UD/fault/triple)
- [x] Updated changelog.md (+v3.526, +v3.525 backfill) and architecture-map.md (top note)
- [x] Backup backups/efi_syscalls.c.v3.526.cr3registry.bak; QEMU count==0 every run (finally-cleanup)

## NEXT SESSION — wine address-space reservation loop
Wine (no preloader) reserves its 128TB AS by walking the top with
`mmap(high, PROT_NONE, MAP_FIXED_NOREPLACE|MAP_NORESERVE|ANON|PRIVATE)`. Our handler
(efi_syscalls.c:~820) caps user AS at 32GB and returns -ENOMEM for va>=0x800000000 →
wine loops (s9 mmap / sb munmap), never reaching the wineserver handshake. The cap exists
to keep wine's `pages_vprot` table small (32GB for 128TB otherwise). Real fix likely =
make wine detect a SMALL user_space_limit cleanly (so it reserves a small range), or honor
MAP_FIXED_NOREPLACE map-or-EEXIST semantics so wine's reserve_area terminates. Deep wine-VM
work — its own increment.

## QEMU safety
- runner: scripts/qwine_boot.ps1 (kill+confirm count==0 before/after in finally)
- one VM at a time; -no-reboot; -display none
