# Guardian Council — Substrate S3: survive ExitBootServices (v2.48.0)

**Task:** THE milestone — exit boot services and prove Amni-Core runs with NO firmware:
own GDT/IDT/CR3/timer permanently, draw to the raw framebuffer, spin on our timer. One-way,
behind a SEPARATE `kgo`/`takeover` command.

- **Architect:** Order matters. Capture fb (base/stride/w/h/is_bgr from gG) + pre-build our
  tables FIRST (`amni_sub_prepare`: GDT, IDT with selector 0x08, PML4). Then `cli`, get the
  FINAL memory map into a STATIC buffer (no allocation → key stays fresh), call
  `exit_boot_services(gImageHandle, key)` with a retry loop (re-fetch map+key on
  EFI_INVALID_PARAMETER). Only AFTER success: `amni_sub_takeover_install` (lgdt+CS=0x08, lidt,
  load CR3, PIC remap+PIT+unmask IRQ0), `sti`, then draw + spin forever.
- **Sentinel:** After exit there is NO firmware — no gBS, no gOut, no gop->blt. Only raw fb
  writes (gG.fb is a PCI BAR, persists; mapped by our identity tables), raw COM1 serial
  (ser_putc already uses port 0x3F8 — reusable), our timer, our tables. IDT gates MUST use
  selector 0x08 (valid only after our GDT loads). Interrupts OFF from before get_memory_map
  through the table install (a stray IRQ between exit and our IDT = crash). If
  exit_boot_services FAILS, we're still in boot services — report rc, sti, return to the shell
  gracefully (don't brick). Gate behind `kgo`, SEPARATE from the reversible `substrate` probes,
  so boot_smoke + normal boot are untouched.
- **Scholar:** The UEFI exit dance: get_memory_map gives a map_key; ANY map change invalidates
  it, so it must be the last boot-services call before exit. A static map buffer avoids the
  allocate-invalidates-key trap. exit_boot_services is a void* in our struct → cast to
  efi_status_t(*)(efi_handle_t,uint64_t). EFI_SUCCESS=0.
- **Engineer:** Reuse FONT8X8 (pure data) for text; pixel pack via host-testable
  `amni_sub_pack_pixel(r,g,b,bgr)` (matches gfx's {b,g,r,a} for BGRX). Draw the proof banner +
  a live POST-EBS tick counter that climbs (driven by IRQ0), redrawn each tick; raw-serial
  "POST-EBS alive ticks=N". Verify: qshot the framebuffer + serial in QEMU → screenshot.
- **Pathfinder:** This is the moment Amni-Core owns the machine. After it: S4 threads+scheduler
  on the timer tick, then S5 the GPU (PM4 ring; real dispatch needs real silicon).

**Verdict (5/5):** Build `kgo` — prepare tables, exit boot services (retry dance), install our
state permanently, draw to the raw fb + spin on our timer. Host-test the pixel packer; verify
live in QEMU with a screenshot. Ship v2.48.0. Honest: one-way, separate command; if exit fails
report exactly how far; QEMU fb only (real GPU is S5).
