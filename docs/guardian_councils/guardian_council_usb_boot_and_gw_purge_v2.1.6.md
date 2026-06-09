# Guardian Council — Bootable USB + purge the DeFi `_gw` padding (v2.1.6)

**Owner ask:** "Keep making it a REAL OS... something I can run on a flash drive by Friday" + "that DeFi stupid set of changes" should go.

## Guardians

**Pathfinder** — The deadline item is *bootability on a real flash drive*, not more subsystems. Amni-Core is a UEFI application: firmware auto-loads `\EFI\BOOT\BOOTX64.EFI` from a FAT volume. So the deliverable is (1) a one-shot build+stage, (2) a safe USB imager, (3) clear boot docs — not a new kernel feature. ✔

**Sentinel** — A USB-imaging script that formats drives is dangerous. It MUST refuse the system/boot disk, refuse non-USB/SD bus types, refuse oversized disks (a 1.8 TB external HDD is not a flash drive), and default to a dry-run preview — only writing with explicit `-Force`. Verified against the real machine: C: (system NVMe) and a 1.8 TB USB HDD are both refused. ✔

**Engineer** — Real-hardware boot needs UEFI ConIn keyboard (works on USB-only laptops) + GOP — both already present (`read_key_stroke`/`_ex`, all keyboard handles enumerated). FAT32 via Windows `Format-Volume` is more reliable than a hand-rolled FS image. Provide a Rufus/`cp` manual path too. ✔

**Scholar** — The 1572 `*_gw.c` files are an earlier loop's vanity padding (DeFi venue names), never linked into the boot image. They only pollute `src/`, `include/`, the Makefile, and `test_kernel.c` (1572 includes + 1572 test fns + 1572 calls, ~15k lines). Purge them. ✔

**Architect** — No git here, so don't hard-delete 3144 files — **move** them to `archive/defi_gw_padding/` (reversible, out of the real tree). Strip them from the Makefile and `test_kernel.c` via brace-balanced removal, then prove the real suite still builds + passes. Keep all 516 real test functions. ✔

## Decisions
1. `scripts/build_all.sh` (build kernel + 3 guests, assemble `build/efi_boot/`), `scripts/make_usb.ps1` (safe FAT32 imager, dry-run default), `docs/BOOT_USB.md`.
2. `scripts/run_tests.sh` — reproducible test runner (focused + full suite; full suite needs `/STACK:0x8000000`).
3. Move all `*_gw.{c,h}` to `archive/defi_gw_padding/`; strip Makefile `CORE_SRCS` + `test_kernel.c` gw refs.
4. Verify: EFI links; focused tests pass; full suite 5399/0 after purge.

## Outcome
USB tooling shipped + safety-verified on the real machine. DeFi padding archived (3144 files). Test suite: ~12,943 (padded) → **5,399 real, 0 failed**. EFI image unchanged (438,784 B).
