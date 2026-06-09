# Guardian Council — Substrate S0a: own the GDT (v2.43.0)

**Task:** First substrate step — save the EFI image handle (needed later for
ExitBootServices) and prove Amni-Core can build, load, and run on its OWN GDT, reversibly,
while still inside boot services (so nothing breaks).

- **Architect:** Reuse the seg32.c discipline exactly: file-scope NON-static globals for the
  asm-referenced GDTR images (else they get stripped), RIP-relative `lgdt`, cli/sti + sgdt
  save / lgdt restore around the swap. Factor the pure descriptor builder
  (`amni_sub_build_gdt`) out of the asm probe so it's host-unit-testable.
- **Sentinel:** Keep it REVERSIBLE and minimal-blast-radius. In long mode only CS carries
  meaning (L bit); DS/ES/SS are flat and NOT limit-checked, so DON'T touch them — just
  reload CS via a far return to our 0x08 selector, capture it, restore the firmware GDT, far
  return back to the original CS, sti. Firmware environment fully restored => boot services
  intact => boot_smoke stays green. Build it behind a `substrate`/`ktest` command; the normal
  click-first OS boot path never runs it.
- **Scholar:** 64-bit flat code descriptor = 0x00AF9A000000FFFF (P,DPL0,S,code, G=1, **L=1**);
  data = 0x00CF92000000FFFF. A far return (`push CS; push RIP; lretq`) is the canonical way to
  reload CS after lgdt. The image handle is the first arg to efi_main and is required by
  ExitBootServices(ImageHandle, MapKey) — currently discarded.
- **Engineer:** Host-test the descriptor bytes (L bit set, exact encodings). The asm probe
  can't run on the host (would fault), so verify it LIVE in QEMU: `substrate` prints firmware
  CS, then CS while on our GDT (must read 0x08), then "restored". Serial proof.
- **Pathfinder:** This is S0a. S0b (next) = the IDT + a CPU trap caught by our own handler.
  Then S1 paging, S2 timer, S3 ExitBootServices survival. Each reversible/guarded until S3.

**Verdict (5/5):** Save image handle + own the GDT reversibly behind a command; host-test the
descriptors, verify CS=0x08 live in QEMU. Ship v2.43.0. Honest that this is the GDT half of
S0 and fully reversible (we still live under firmware for now).
