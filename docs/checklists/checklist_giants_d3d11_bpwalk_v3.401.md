# Checklist — Giants: d3d11+WARP #BP stack-walk pin (v3.401)

- [x] Backup efi_main.c (v3.400.bak)
- [x] Build reusable #BP (IDT vector 3) stack-walk debugger: bp_isr (naked) + bp_handler (range-filtered backtrace) + amni_hook_bp
- [x] Wire into dx test: set dxgi load_base/size, hook vector 3 before D3D11CreateDevice(WARP)
- [x] Run -> backtrace captured: innermost dxgi RVA 0x4F278 -> 0x82A85 -> 0x8A400 -> ...
- [x] Disasm innermost frame: CreateDXGIFactory1 throws E_UNEXPECTED (0x8000FFFF) on NULL [rbx]
- [x] Pin the cause: GetModuleHandleA("csrsrv.dll") + LoadLibraryExW(L"ext-ms-win-core-resource..." api-set) both NULL -> factory object not constructed
- [x] changelog v3.401 + docs/d3d11_warp_path.md
- [x] Revert g_dx_test->0, rebuild default green
- [ ] NEXT (v3.402): make GetModuleHandleA/LoadLibraryExW return non-null for csrsrv.dll + ext-ms api-sets (minimal module table) -> see if dxgi factory constructs -> WARP device
- [ ] PARALLEL open: d3d9 builder gate 0x1800070a9; Linux+Mesa-swrast present route for Servo/Amni-Browse
