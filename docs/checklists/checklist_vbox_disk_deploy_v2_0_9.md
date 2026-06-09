# Checklist — VBox Disk Image Carries Programs v2.0.9

Task: Generalize `make_efi_disk.py` so the VirtualBox FAT16 image mirrors the full `build/efi_boot/` tree (programs + fresh kernel), not just BOOTX64.EFI.

- [x] Diagnose: `make_efi_disk.py` hardcoded clusters 2/3/4 for EFI/BOOT/BOOTX64.EFI only; no programs dir; stale kernel in image
- [x] Convene guardian council (`guardian_council_vbox_disk_deploy_v2.0.9.md`)
- [x] Backup original → `backups/make_efi_disk.py.v2.0.8.bak`
- [x] Rewrite as recursive FAT16 tree-mirror: per-dir entry tables with `.`/`..`, on-demand cluster alloc, linked FAT chains, 8.3 names, skip `NvVars`
- [x] Keep identical BPB geometry (boots in VBox unchanged)
- [x] Auto-stage fresh `build/BOOTX64.EFI` + `build/hello.elf` into the tree before mirroring
- [x] Build image + verify by re-parsing: walk FAT chains, byte-compare extracted files to source — HELLO.ELF (2408) and BOOTX64.EFI (424448) both match ✓
- [x] Update changelog → v2.0.9, architecture-map
- [ ] **User verification:** `run_vbox.bat`, then in the OS terminal `ls` + `run hello.elf` → "Hello from Amni-Core!"; also confirm the mouse-click fix is live (clicks work without F9/F10)
- [ ] **Next (v2.1.0):** PE compat — parse import directory, bind IAT to `compat_win32` shim + apply base relocations so a simple real Windows console .exe runs via `wine`
