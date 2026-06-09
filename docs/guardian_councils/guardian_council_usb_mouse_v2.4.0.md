# Guardian Council — USB boot-mouse driver (v2.4.0)

**Problem:** Real-mouse evidence (the maintainer's Razer, via `mousedebug`) showed OVMF's AbsolutePointer/SimplePointer return `EFI_NOT_READY` forever (`as=06 ps=06`, `amax=00`) even on real movement/clicks. The firmware pointer protocols are empty ConSplitter aggregates — no USB pointer driver feeds them. the maintainer's "it's a kernel issue" was correct.

## Proposals

- **Scholar:** `USB_IO: cnt=2` means we already have `EFI_USB_IO_PROTOCOL` on the devices. `usbinfo` proves one is `class=3 sub=1 proto=2` — a HID **boot mouse** with a fixed 3-byte report (`buttons, dx, dy`) on interrupt-IN endpoint `0x81`. We can read it ourselves; no firmware pointer protocol needed.
- **Architect:** Bind once at init: locate the boot-mouse USB_IO handle, `SET_PROTOCOL(boot)` so the report is the fixed format, then `UsbAsyncInterruptTransfer` with a callback that decodes reports into shared state. `poll_mouse` consumes accumulated dx/dy + button bits — same cursor/click pipeline as before. Minimal new surface.
- **Engineer:** Async (not per-frame sync) so we never block the frame loop. Accumulate dx/dy in the callback; OR buttons into `c->ml`/`c->mr`. Cap report length to endpoint max-packet. The callback is EFIAPI = our Win64 ABI, so a plain function works.
- **Sentinel:** Get the `EFI_USB_IO_PROTOCOL` vtable order right (UEFI spec: `UsbPortReset` is LAST; descriptor getters at slots 6–10). A wrong slot silently fails. Guard against missing endpoints / non-boot devices (skip if not class3/proto2). Don't touch boot/file paths.
- **Pathfinder:** This is the real win and it transfers to hardware — real USB/BT mice enumerate as the same boot-mouse class, so the driver lights up the maintainer's Razer when booting natively off the USB.

## Verdict — UNANIMOUS

Write a USB HID boot-mouse driver via `EFI_USB_IO_PROTOCOL`: enumerate → match class3/proto2 → `SET_PROTOCOL(boot)` → async interrupt transfer → decode `buttons/dx/dy/wheel` → feed cursor + `c->ml`/`c->mr` + scroll. Keep it behind no flag (it's the real input path); add `usbinfo`/`mousedebug` for evidence and a `clk=` click-edge counter to verify end-to-end. Switch launchers to `qemu-xhci`+`usb-mouse`. Verify by injection (decodes movement+buttons, registers clicks) and by the maintainer's real mouse.
