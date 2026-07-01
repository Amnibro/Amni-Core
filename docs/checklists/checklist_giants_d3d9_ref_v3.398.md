# Checklist — Giants: d3d9 REF device path (v3.398)

Goal (loop): build the DLLs/GUIs to run real Claude desktop, Steam, Amni-Browse natively.
This rung advances the Steam/DirectX track (real d3d9 REF software device).

- [x] Scan architecture + giants docs (giants_critical_path.md, changelog head, claude_app_plan)
- [x] Confirm toolchain: clang 22 + lld-link + QEMU build→boot→serial verify works (1.28MB EFI)
- [x] Backup originals (efi_main.c.v3.397.bak, win32_display.c.v3.397.bak)
- [x] Reproduce edge: g_d3d9_test=1 → real IDirect3D9 factory, GetAdapterCount=1, CreateDevice(REF) hr=0x8876086A, 0 faults
- [x] Reusable harness scripts/qd3d9.ps1
- [x] Static forensics: pin format-caps table builder (0x1800070a9) + store (0x7751, +0x168) + consumer (~0x4b80) + helper (0x18003ff70)
- [x] Implement full traced D3DKMT* GDI32 surface (~90 fns) — eliminates D3DKMT WIN-MISS
- [x] Measure: ZERO KMT: calls fire on REF build → UMD/D3DKMT path RULED OUT (internal/static table, gated)
- [x] Document docs/d3d9_ref_path.md (incl. the negative result)
- [x] Revert g_d3d9_test → 0, rebuild, verify default boot builds clean (green)
- [x] Update changelog → v3.398.0
- [ ] NEXT iteration: decode the builder gate / 0x18003ff70; probe GetAdapterDisplayMode + CheckDeviceType vtbl methods; QMP RIP-sample CreateDevice(REF) to pin the 0x8876086A site
- [ ] FUTURE: REF device → render+blit a frame; parallel d3d11+WARP track for Amni-Browse/Claude
