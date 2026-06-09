# Checklist — USB boot-mouse driver (v2.4.0) — DONE

- [x] Real-mouse evidence captured (`build/qmouse.log`): firmware pointers `as=06 ps=06 amax=00` even on real input → confirmed kernel issue
- [x] Add `EFI_USB_IO_PROTOCOL` + interface/endpoint/device-request descriptors to `efi.h` (correct vtable order; PortReset LAST)
- [x] `usbinfo` shell command → enumerated `class=3 proto=2` HID boot mouse on ep `0x81`
- [x] Fixed vtable mis-order bug (get_interface_descriptor was at wrong slot → silent fail)
- [x] `usb_mouse_init`: locate boot-mouse USB_IO, `SET_PROTOCOL(boot)`, register async interrupt transfer
- [x] `usb_mouse_cb`: decode 3-byte report → accumulate dx/dy/wheel, latch buttons
- [x] `poll_mouse`: apply USB movement to cursor, OR buttons into `c->ml`/`c->mr`, wheel→scroll
- [x] Always-on `clk=` click-edge counter; `MH` shows `usb/un/ub/clk`
- [x] `bash scripts/build_efi.sh` + `build_all.sh` → 347648 bytes deployed
- [x] Headless proof: `UOK dx=30 dy=20` (movement), `UOK btn=01` (press), `clk=4` (clicks registered)
- [x] Boots clean under `qemu-xhci` (usb-mouse + usb-tablet); keyboard intact
- [x] Launchers → `qemu-xhci`+`usb-mouse`+`usb-kbd` (`qemu.ps1`, `qemu_chat.ps1`, `qemu_mouse.ps1` default `mouse`)
- [x] `boot_smoke.ps1` liveness marker switched to `AUTORUN: done`
- [x] `bash scripts/run_tests.sh` → 5,399 passed, 0 failed
- [x] changelog.md (2.4.0) + architecture-map.md + memory updated; backups saved
- [x] USB D: refreshed (347648 bytes)
- [ ] **PENDING the maintainer:** real-Razer test in `qemu_mouse.ps1` (move+click → expect `UOK`/`clk` to climb, cursor moves, clicks work)
