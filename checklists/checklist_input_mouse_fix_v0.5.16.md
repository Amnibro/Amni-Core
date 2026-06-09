# Checklist — Input Mouse Fix + VM Resolution (v0.5.16)

**Date:** 2026-04-17
**Scope:** Fix broken mouse clicks in VirtualBox, zero-input failure in QEMU, and low-resolution GOP framebuffer in both VMs.

## Root Causes Diagnosed
- [x] VirtualBox clicks broken: `poll_mouse` overwrote `c->ml/c->mr` from stale `ps2_btn` every tick, then OR-merged AbsolutePointer buttons — but EFI `get_state` returns `EFI_NOT_READY` on polls with no state change, so held/drag buttons decayed to 0 within one tick.
- [x] QEMU no input: `run_vm.bat` attached `-device virtio-tablet-pci` alongside `-device usb-tablet`. `init_abs_pointer` iterates all matching handles and keeps the *last* one — virtio-tablet has no EFI driver, so the AbsolutePointer pointer latched onto a non-functional handle.
- [x] Low resolution: both VMs defaulted to 1024×768 because QEMU `-vga std` and VirtualBox VBoxSVGA without explicit EFI resolution hint only expose legacy VGA modes.

## Changes Made
- [x] `src/kernel/efi_main.c`: Added `static uint8_t abs_btn_latch=0;` alongside other input state (line 403).
- [x] `src/kernel/efi_main.c`: Rewrote `poll_mouse` (line 824-878) to latch AbsolutePointer button state across `EFI_NOT_READY` polls, and compute `c->ml/c->mr` as `(ps2_btn | abs_btn_latch)` after all sources have written.
- [x] `run_vm.bat`: Dropped `-device virtio-tablet-pci`. Swapped `-vga std` for `-device VGA,edid=on,xres=1440,yres=900,vgamem_mb=32`. Added `-device usb-kbd` for symmetry.
- [x] `setup_vbox.bat`: Added `VBoxInternal2/EfiGraphicsResolution=1440x900` + `GUI/ScaleFactor=1.0` extradata lines.
- [x] `run_vbox.bat`: Added idempotent `setextradata` for the resolution hint so existing users benefit without re-running setup.

## Backups
- [x] `backups/efi_main.c.v0.5.16.bak`
- [x] `backups/run_vm.bat.v0.5.16.bak`
- [x] `backups/setup_vbox.bat.v0.5.16.bak`
- [x] `backups/run_vbox.bat.v0.5.16.bak`

## Verification
- [ ] `make efi` builds clean (user to confirm).
- [ ] VirtualBox: cursor moves, left click fires on button, window drag works across multiple ticks (user to confirm).
- [ ] QEMU: cursor appears, clicks register via USB tablet (user to confirm).
- [ ] Both VMs: framebuffer reports ≥ 1280×800 in the kernel terminal (user to confirm).

## Deferred (not in scope)
- `init_abs_pointer` / `init_pointer` "last handle wins" — won't matter once the interfering virtio-tablet is gone; revisit only if VBox with multiple USB tablets breaks.
- Scrollwheel (`scroll_delta`) is still only wired via SimplePointer path; AbsolutePointer has no scroll field in EFI spec, so no action needed.
