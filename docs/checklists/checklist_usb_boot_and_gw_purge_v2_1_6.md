# Checklist — Bootable USB + DeFi gw purge (v2.1.6) — COMPLETE

## Bootable USB (the Friday deliverable)
- [x] scripts/build_all.sh — build kernel + ELF/PE/Mach-O guests, assemble build/efi_boot/ (clean each run)
- [x] scripts/make_usb.ps1 — FAT32 USB imager; ASCII-only (PS 5.1 mangled UTF-8 dashes)
- [x] Safety gates: refuse system/boot disk, refuse non-USB/SD bus, refuse >128 GB, dry-run unless -Force
- [x] Verified on real machine: C: (system NVMe) refused; 1.8 TB WD Passport (USB) refused as oversized
- [x] docs/BOOT_USB.md — build, write (script + manual/Rufus), boot, try, troubleshoot (Secure Boot off, FAT32)
- [x] Confirmed real-HW input path = UEFI ConIn (read_key_stroke/_ex, all kbd handles) + GOP

## Purge DeFi `_gw` padding
- [x] Backups: test_kernel.c.pre_gw_purge.bak, Makefile.pre_gw_purge.bak
- [x] scripts/purge_gw.py — strip gw includes + brace-balanced gw test fns + gw calls from test_kernel.c; strip gw lines from Makefile CORE_SRCS + fix dangling continuation
- [x] Moved 1572 *_gw.c + 1572 *_gw.h to archive/defi_gw_padding/ (reversible; not in boot image)
- [x] src/ + include/ now 0 gw files; 518 real kernel .c remain
- [x] test_kernel.c: 25620 -> 10215 lines; 516 real test fns preserved; my TLS AEAD edits intact; 0 residual gw refs; syntax clean
- [x] Makefile CORE_SRCS: 2177 -> 605 lines

## Verification
- [x] scripts/run_tests.sh — one-command runner (focused + full suite, /STACK:0x8000000)
- [x] EFI image links clean (438784 B, unchanged)
- [x] Focused: elf/macho/pe/crypto/tls/pm4 all PASS
- [x] Full suite: 5399 passed, 0 failed (was ~12,943 padded)
- [x] changelog v2.1.6 + architecture-map header + version bump
