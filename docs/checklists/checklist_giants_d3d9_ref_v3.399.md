# Checklist — Giants: d3d9 REF root-cause narrowing (v3.399)

- [x] Backup efi_main.c (v3.398.bak), win32_display.c (v3.397.bak)
- [x] Add vtable-method probes to gated d3d9 test (GetAdapterDisplayMode/ModeCount/CheckDeviceType/GetDeviceCaps)
- [x] Multi-mode EnumDisplaySettings shim (6 modes, dmSize=220, DM_DISPLAYFREQUENCY) — real correctness gain
- [x] Run + measure: GetAdapterDisplayMode OK (Fmt=22,60Hz); GetAdapterModeCount=0 (cached-empty, zero calls); CheckDeviceType faults on empty +0x168 caps table
- [x] Rule out ADAPTERTYPE Software bit as the gate (0x7->0x3 no change; reverted to 0x7)
- [x] Decode table lifecycle: builder 0x1800070a9 / destructor 0x180004b40 / 0x18003ff70=free
- [x] Revert g_d3d9_test->0, rebuild default green
- [x] changelog v3.399, docs/d3d9_ref_path.md updated
- [ ] NEXT (v3.400): disasm builder 0x1800070a9 caller + gate (why never runs/runs empty)
- [ ] NEXT (v3.400): head-to-head run d3d11+WARP (g_dx_test) with the new D3DKMT+display shims — WARP software rasterizer may reach pixels without d3d9's display-table gate
