# Checklist — Giants: d3d11+WARP head-to-head (v3.400)

- [x] Backup efi_main.c (v3.399.bak), win32_security.c (v3.399.bak)
- [x] Add scripts/qdx.ps1 harness (boot + capture DX-TEST/KMT/QAI/GP/DXGI/fault)
- [x] Run g_dx_test with new D3DKMT+display shims -> D3D11CreateDevice(WARP) deep into DXGI, #BP at dxgi RVA 0x289BD
- [x] Disasm-reclassify the wall: NOT a bad jump -> THROW_IF_FAILED(neg HRESULT) -> fatal handler returns -> int3 #BP
- [x] Add D3DKMTGetSharedResourceAdapterLuid(real LUID)/SetStereoEnabled + 4 misc D3DKMT
- [x] Add ConvertStringSecurityDescriptorToSecurityDescriptorW/A + SetSecurityDescriptorSacl + GetSecurityDescriptorDacl/Sacl
- [x] Re-run: those WIN-MISS gone, fault UNCHANGED -> failing HRESULT is dxgi-internal (display/adapter)
- [x] docs/d3d11_warp_path.md + changelog v3.400
- [x] Revert g_dx_test->0, rebuild default green
- [ ] NEXT (v3.401): IDT #BP (vector 3) handler -> stack-walk the THROW_IF_FAILED caller + read %ecx HRESULT -> pin the exact failing dxgi op
- [ ] PARALLEL: d3d9 builder gate (0x1800070a9) still open; and evaluate Linux+Mesa-swrast present path for Servo/Amni-Browse (critical-path doc's most-reachable giant route)
