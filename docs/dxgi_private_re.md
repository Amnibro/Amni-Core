# DXGI private adapter interface — RE notes (authorized 2026-06-19)

Goal: finish real d3d11 WARP `D3D11CreateDevice` by implementing dxgi's PRIVATE adapter
interface methods that d3d11 calls during device-create. (Anthony lifted no-RE for THIS gate.)
Real WARP rasterizer is already engaged (builtin IDXGIFactory2 shim -> WARP adapter ->
real `OpenAdapter10_2`). Shim lives in `src/kernel/giants/dxgi_shim.c` (g_priv object).

## Private interface GUIDs (d3d11 QI's the adapter for these)
- PRIV1 `{7abb6563-02bc-47c4-8ef9-acc4795edbcf}` — d3d11 .rdata RVA 0x1fe9d0
- PRIV2 `{3c8d99d1-4fbf-4181-a82c-af66bf7bd24e}` — d3d11 .rdata RVA 0x1fca20
- PRIV3 `{0aaea10a-...}` — third QI, granted in shim

## d3d11 call sites (image base 0x180000000)
- PRIV1 QI: 0x37453, 0x375a0, 0x376b0, 0xad60b
- PRIV2 QI: 0x85a28, 0x9fb50, 0x9fcb9, 0xadf50
- `OpenAdapter10_2` string RVA 0x1faa50; GetProcAddress xref 0x36501, 0x365a4
- WARP-open device-create function ~0x36500..0x37700 (calls OpenAdapter10_2 + QI PRIV1 +
  D3D11CoreCreateLayeredDevice/D3D11CoreRegisterLayers); the icall thunk is 0x1d2010
  (CFG `__guard_dispatch_icall` -> jmp rax); throw helper 0x283f0.
- PRIV2 device-create usage at 0x9fb50: QI -> method 18 (vtable +0x90) writes out@[rsp+0x50]
  -> ... -> Release(+0x10).

## Methods d3d11 calls (runtime trace order)
QI PRIV -> 18 -> QI PRIV -> 11 -> 5 -> 4 -> [OpenAdapter10_2] -> **9 (the breaker)**.
- vtable offsets: method N = +(N*8). 18=+0x90, 11=+0x58, 9=+0x48, 5=+0x28, 4=+0x20.

## Method 9 — the wall
d3d11 reads method 9's OUTPUT and CALLS INTO IT as a function table -> with NULL/garbage/
zeroed output d3d11 wanders (RIP=0 / low addrs, no OVMF exception). Tried (failed): return
S_OK no-output; zero the out buffers (ds_zero_out); `*out = g_noop_table` (table of
S_OK-returning noops). None advance past `PRIV vt[9]`. So method 9's output structure is
NOT a flat fn-table-at-*out, OR the out-param isn't rdx, OR the table entries need real
behavior/outputs.

## Method 9 SIGNATURE decoded (runtime arg-log, v3.422)
Runtime regs at the vt[9] call: `rcx=rdx=0xb3fcc420` (==&g_priv; the kernel/BOOTX64.EFI loads
in the 0xB3 range, so `this` and a ctx both = this), `r8=0xbbfb8d60` (OUT buffer in d3d11's
heap), `r9=0x38=56` (buffer size in bytes = 7 qwords). So: `method9(this, ctx, OUT void* buf,
SIZE 56)`.
- Filled buf with 7 traced fn-pointers -> d3d11 calls NONE of them (0 TBLFN). So the 56 bytes
  are DATA (caps/sizes/LUID/a pointer), NOT a fn-table d3d11 calls directly.
- d3d11 still wanders after vt[9] -> it reads a value/pointer OUT of the 56-byte struct and
  uses it (deref/offset) wrongly with my placeholder data.
- WARP-open fn 0x36500..0x37700: OpenAdapter10_2 GetProcAddress xref 0x365a4; many icalls.
  The vt[9] call sets r8=buf, r9=0x38 (didn't grep cleanly; r9 likely loaded from a local).

## NEXT (two RE routes to the 56-byte struct contents)
- (A) Disasm how d3d11 CONSUMES buf after vt[9] (which offsets it reads, what it derefs/calls)
  in the 0x36500 fn -> infer the struct layout d3d11 expects.
- (B) Disasm the REAL dxgi.dll's method-9 implementation (find the private-adapter vtable in
  dxgi via its QI, read vtable[9], disasm what it writes to the 56-byte out) -> copy it exactly.
Route B is more direct (ground truth from the real DLL).

## v3.423 recon — private graph is tangled; PIVOT to the factory
Dxgi implements the private interface via a NESTED object graph: dxgi adapter QI's an internal
sub-object `[adapter+0x110]` for PRIV1 (dxgi 0x132a2) then calls ITS methods; the PRIV GUIDs
(0xd51e8, 0xd5ab0) sit in a packed IID ARRAY in .rdata (no adjacent {GUID,vtable} entries), so
the QI-response is table/loop-driven, not a simple lea-per-GUID. Hand-RE-replicating each
private method's exact struct (method 9 = 56-byte data, +18/11/5/4, +WARP DDI, +present) is
impractical and slow.
LEVERAGE PIVOT: make the REAL dxgi factory CreateDXGIFactory succeed (fail-fast at dxgi RVA
0x289bd, internal [rbx]==0 -> E_UNEXPECTED). If the real factory builds, it creates a REAL
adapter whose private interfaces are ALL real -> d3d11 device-create just works, ZERO method
replication. ONE RE target vs N. Prior hypothesis was win32k-compositor coupling; re-RE 0x289bd
now (RE authorized) to find what creates [rbx] and whether it's stubbable without full win32k.
Scope reminder (for direction): even past dxgi, WARP DDI device-create needs the D3DKMT/GPU-mem
layer for software command buffers, then swapchain/present, then the 121MB giant app (same OVMF
>32MB read limit that blocks the Node/Claude path). The Node/Claude giant was closer to an
actual running program (real Claude CLI already runs; blocker is environmental, not RE).

## v3.424 BREAKTHROUGH — real factory builds (csrsrv fix), shim retired
CreateDXGIFactory1 (0x4f1eb..0x4f278): `GetModuleHandle("csrsrv.dll")` @0x4f1fe; `jne 0x4f232`
if present SKIPS creation (0x4f20f..0x4f22d) -> `cmp [rbx],0; je 0x4f26e` -> ecx=0x8000FFFF
(E_UNEXPECTED) -> fastfail. Our GetModuleHandle returned a fake handle for ALL names => csrsrv
"present" => no factory. FIX = report csrsrv.dll as not-loaded (win_mod_absent, A+W+Ex). Set
dxgi_shim g_use_real_dxgi=1 so d3d11 uses the REAL dxgi factory. Now the real factory builds
(D3DKMTGetSharedResourceAdapterLuid/SetStereoEnabled + CreateGameConfigStoreClient run). So the
whole private-interface replication problem is MOOT — the real adapter is real.
NEXT: provide the new gaps so device-create completes — CreateGameConfigStoreClient (likely
optional -> return a fail HRESULT and see if dxgi skips), ext-ms-win-dxcore-l1-1-0!
DXCoreCreateAdapterFactory (map to staged dxcore.dll / load it), and the unimpl call at dxgi
0x4c257 (UM@0xb1c13257). Then re-run and watch for D3D11CreateDevice returning S_OK.

## v3.425+ — device-create surface mapped; dxcore-by-ordinal is a hard blocker
After the factory builds, d3d11's adapter/device-create imports 40+ D3DKMT functions BY ORDINAL
from ext-ms-win-dx-d3dkmt-dxcore-l1-1-0/2/3 (ordinals seen: 4,5,6,7,8,50,69,71,74,76,81,88,
100-138,205,...). These api-set DLLs are VIRTUAL (no file in System32/downlevel) -> no
ordinal->name table available -> can't cleanly route them to win32_display's by-name D3DKMT
stubs. The loader also drops the ordinal (resolve(dll,"") in loader_pe.c ~L266/295), so even a
per-ordinal handler needs a loader change first. Options: (a) generic D3DKMT stub for all (low
confidence; adapter ENUM needs real returns), (b) obtain the api-set ordinal->name table
(no source on hand), (c) loader change to pass ordinal + a hand-built map. Plus still ahead:
WARP DDI software device-create (needs real D3DKMT memory/cmd behavior), present (compositor or
offscreen+blit), then the 121MB app (OVMF >32MB read limit). => checkpoint with Anthony.

## (older) NEXT (runtime-trace RE — more precise than static)
1. In ds_p9 log the raw arg regs (rcx/rdx/r8/r9) to see the real out-param location.
2. Fill the out with pointers to a TRACED handler (logs when called + its args) to learn the
   table shape + what d3d11 expects each entry to do.
3. Cross-ref with the 0x36500 function's register setup for the method-9 icall to get the
   exact signature.
Verify: scripts/qdx.ps1 (+ qdx_rip.ps1 RIP sampler). Gated g_dx_test in efi_main.c.
