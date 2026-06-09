# Guardian Council — v0.27.0 "Armor"

## Convened 2026-04-19 for /loop autonomous iteration

### Architect
Seven modules that armor the OS against untrusted software, untrusted firmware, and failing hardware: flatpak (sandboxed app runtime), snap_pkg (confined packages), appimage (self-contained images), fwupd (firmware update daemon with signature), dkms (out-of-tree kernel modules), usbguard (USB device policy), smartd (SMART health monitoring). Zero collisions (snapshot.h is Timeshift, distinct from snap_pkg.h). Verdict: **BUILD**.

### Sentinel
- **flatpak**: install refuses duplicate app_id; runtime required; permission set is allow-list not deny-list.
- **snap_pkg**: install refuses duplicate name; confinement ∈ {strict, classic, devmode}; channel ∈ {stable, candidate, beta, edge}.
- **appimage**: register refuses duplicate path; exec refuses integrity_ok=0.
- **fwupd**: enroll refuses unsigned payload; apply refuses if sig hash missing.
- **dkms**: register refuses duplicate (module, version) pair; build refuses inactive kernel.
- **usbguard**: apply refuses unknown device; default-policy ∈ {allow, block}; per-device override beats default.
- **smartd**: register refuses duplicate device; check returns enum HEALTHY/WARNING/FAILING based on reallocated_sectors + temperature thresholds.

### Scholar
- Flatpak app manifest + runtime refs
- Snapcraft confinement model
- AppImage Type 2 ELF format
- fwupd LVFS signed firmware
- DKMS dynamic kernel module source
- USBGuard device rule language
- SMART attribute spec (ATA/SCSI)

### Engineer
Caps: 8 flatpak apps × 4 runtimes each, 8 snap packages, 8 appimages, 8 fwupd devices, 8 dkms modules, 16 usbguard devices, 8 smartd devices. All fixed-size.

### Pathfinder
Build order: flatpak, snap_pkg, appimage, fwupd, dkms, usbguard, smartd. ~75 new T() calls projected.

## Verdict: **5-0 BUILD**
