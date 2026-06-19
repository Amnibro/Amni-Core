# Amni-Core Giants Roadmap (multi-agent scout synthesis, 2026-06-18)

Ranked by distance to a REAL rendered frame, given Amni-Core's current state.

## #1 CLOSEST — Steam via d3d9 + d3dref9 (REF rasterizer)
- Steam's bootstrap graphics = **D3D9** (`Direct3DCreate9`), NOT D3D11/DXGI.
- **`d3dref9.dll`** (the D3D9 reference rasterizer) is **present on disk (~490KB)**, closure = 4 import DLLs / 95 symbols all already covered, **ZERO GPU imports** (no D3DKMT, no win32u, no dxgi, no dxcore). A `D3DDEVTYPE_REF` device renders **100% in CPU** inside d3dref9.
- This route **structurally dodges BOTH walls** the d3d11 path hits (DXGI display hang + the GPU/D3DKMT wall).
- Gap to a frame ≈ **~5 GDI blit thunks** in win32_thunks.c: `CreateDIBSection`, `CreateCompatibleBitmap`, `CreateDIBitmap`, `StretchBlt`, `CreateNamedPipeA` (CreateCompatibleDC/SelectObject/GetDeviceCaps already exist) → blit the rendered DIB to the framebuffer.
- Critical path: stage d3d9.dll + d3dref9.dll in programs/ (user DLLs, loader already handles) → verify d3d9 LoadLibrarys d3dref9 via its `D3D9GetSWInfo` hook → **force D3DDEVTYPE_REF at CreateDevice** (a HAL device would hit ~90 unimplemented D3DKMT* win32u syms — REF avoids them) → implement the ~5 GDI thunks → blit. Open unknown: does Steam's bootstrap accept REF vs demand HAL (test, don't assume).

## #2 MIDDLE — Amni-Browse (Servo)
- Binary inventory is GREEN: full static closure 100% present on this machine (37 EXE imports shuntable + 20 GStreamer/GLib DLLs copyable from C:\Program Files\gstreamer). 0 missing files.
- BUT heavy behind it: 744 EXE symbols + hundreds across the GStreamer DLLs that must WORK (not just resolve); GStreamer is a **plugin-loading runtime** (LoadLibrarys 100+ plugin DLLs at runtime, wants audio/video devices); and it renders through **d3d11/DXGI = the proven hang**. TRAP: 0-missing-files is a green light to STAGE, not to RUN.

## #3 FARTHEST — Claude (Chromium/Electron)
- Staged `chrome.exe` is just the **launcher stub**. NOT staged: chrome_elf.dll, chrome.dll (~200MB engine), ANGLE (libEGL/libGLESv2), Electron, Node, Claude Desktop bundle.
- Also needs multiprocess + token sandbox (CreateProcessAsUserW), the ANGLE→D3D11/DXGI graphics path (same DXGI base), + the engine payload. Largest, mostly-unbuilt gap.

## HIGHEST-LEVERAGE BUILD for the d3d11 path — fake DXGI shim
- d3d11 statically imports **exactly ONE** function from dxgi: **`CreateDXGIFactory2`**. Shim it (resolver checks batches before the real DLL export) to return a **fake IDXGIFactory we own** → DXGI's real win32k-backed enumerator never runs (bypasses the dxgi #BP / display hang entirely).
- Implement 2 small COM vtables: **IDXGIFactory** (EnumAdapters* → one fake software adapter, else DXGI_ERROR_NOT_FOUND; CreateSwapChain* → E_NOTIMPL) and **IDXGIAdapter** (GetDesc1 → DXGI_ADAPTER_FLAG_SOFTWARE; **EnumOutputs → DXGI_ERROR_NOT_FOUND = zero outputs**, the key "skip output enumeration" lever; CheckInterfaceSupport → S_OK).
- Backstop thunks → fail fast not spin: D3DKMTQueryAdapterInfo/OpenAdapterFromLuid/Escape, GdiEntry13 → STATUS_NOT_FOUND; **DwmpDxgiIsThreadDesktopComposited → FALSE** (kills the DWM spin); DwmpDxGetWindowSharedSurface → E_FAIL.
- Result: `D3D11CreateDevice(WARP, pSwapChainDesc=NULL)` returns S_OK with dev!=NULL, headless; WARP's self-contained software rasterizer renders. ~2 COM vtables + 1 thunk override, no win32k emulation. Unblocks BOTH Amni-Browse and Claude.

Full scout output: tool-results/bi2ssva7w.txt (workflow wf_6af077cd-0d3).
