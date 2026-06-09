# Guardian Council — Substrate S5 (gpuscan): locate the GPU on PCI (v2.51.0)

**Task:** First GPU step — enumerate the PCI bus via raw config-space I/O, find the display
controller (class 0x03) + its framebuffer BAR, verify it against our GOP framebuffer. Read-only,
reversible, under firmware.

- **Architect:** PCI config mechanism #1: address = 0x80000000 | bus<<16 | dev<<11 | fn<<8 |
  (reg & 0xFC) to port 0xCF8 (outl), data from 0xCFC (inl). Walk bus/dev/fn, read vendor (reg
  0x00; 0xFFFF = absent), class (reg 0x08), BAR0 (reg 0x10). Factor the pure address/BAR decode
  (`amni_pci_cfg_addr`, `amni_pci_bar_base`, `amni_pci_bar_is_mem64`) into ksubstrate.c so they're
  host-testable; the raw port reads live in efi_main's `gpuscan`.
- **Sentinel:** READ-ONLY — we do not write BARs, so nothing changes; fully reversible, runs
  under boot services, returns to the shell, boot_smoke untouched. NO new takeover. Honest: this
  LOCATES the GPU; it does NOT dispatch anything.
- **Scholar:** QEMU `-vga std` = Bochs/QEMU VGA, vendor 0x1234 device 0x1111, class 0x0300, BAR0
  = linear framebuffer aperture. On real HW the 7800 XT is 1002:xxxx class 0x0300. Memory BAR:
  bit0=0; bits[2:1]=00 (32-bit)/10 (64-bit); base = bar & ~0xF.
- **Engineer:** `gpuscan` dumps each device (bus:dev.fn vendor:device class BAR0) to serial +
  the display-controller summary to the terminal; compares BAR0 base to gG.fb (~0x80000000). A
  match = "GPU device located, framebuffer BAR confirmed." Host-test the config-address + BAR
  decode. Screenshot the device list + match.
- **Pathfinder:** This is GPU step 1 (find it). Next: map its MMIO BAR + wire pm4.c into the OS
  (`pm4test` dumps a real PM4 ring). Then the HONEST boundary — a live PM4 dispatch needs real
  AMD silicon (bare-metal 7800 XT) or virtio-gpu; QEMU std-vga can't. Surface that to the maintainer.

**Verdict (5/5):** Build `gpuscan` (raw PCI walk → display controller + framebuffer BAR vs GOP
fb), reversible; host-test the PCI/BAR decode, verify live in QEMU. Ship v2.51.0. Honest: this
finds the GPU; real compute dispatch is gated on real hardware (named clearly).
