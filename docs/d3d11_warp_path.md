# D3D11 + WARP path — forensic map (Amni-Browse/Claude DirectX track)

WARP = Microsoft's software D3D rasterizer (no GPU). d3d11+dxgi+d3d10warp all LOAD on Amni-Core
and `D3D11CreateDevice(WARP)` executes deep into DXGI. Run: `g_dx_test=1`, build, `scripts/qdx.ps1`.

## Where it walls (v3.400, reclassified)
Fault: **#BP (vector 3)** at **dxgi RVA 0x289BD** (was reported as "bad jump into int3 padding").
Disasm shows 0x289BD is `int3` padding immediately AFTER:
```
180028984  <throw-if-failed helper>: sub $0x48,%rsp ; test %ecx,%ecx ; js 0x180028992 ; ret
180028992  : lea <errstr 0x1800cde30>,%rax ; ... ; lea <fmt 0x180102030>,%rdx
1800289b7  : call 0x180071b4b           ; fatal handler = jmp *[0x1800d32e8] (RaiseFailFast-style)
1800289bc  : int3  <- RIP lands here    ; unreachable padding after the no-return fatal call
```
So this is **NOT a bad jump** — dxgi calls a `THROW_IF_FAILED(hr)` helper with a **negative HRESULT**,
builds an error report, and calls its fatal handler; the fatal handler `jmp`s through slot
`0x1800d32e8` which RETURNS (instead of terminating) → falls into `int3` → #BP.

## What was ruled OUT (v3.400)
The fail-fast fires right after dxgi GetProcAddress's `D3DKMTGetSharedResourceAdapterLuid` +
`D3DKMTSetStereoEnabled`, and the trace showed `ConvertStringSecurityDescriptorToSecurityDescriptorW`
+ `SetSecurityDescriptorSacl` as WIN-MISS (BOOL→FALSE → likely THROW_IF_WIN32_BOOL_FALSE).
Implemented ALL of these (giants/win32_display.c D3DKMT LUID/stereo with real LUID fill;
giants/win32_security.c ConvertStringSD*/SetSecurityDescriptorSacl/GetSecurityDescriptorDacl/Sacl)
→ their WIN-MISS lines are GONE, but **the fault is unchanged**. So none of them is the culprit.

## v3.401 — #BP stack-walk pinned the EXACT failing op
Built a reusable `#BP` (IDT vector 3) handler (efi_main.c bp_isr/bp_handler/amni_hook_bp) that
range-filters return addresses to the dxgi image and prints the backtrace. Armed before
`D3D11CreateDevice(WARP)`. Backtrace (innermost first, dxgi RVAs):
`0x4F278 → 0x82A85 → 0x8A400 → 0x628D1 → 0x2A9EE → 0x29318 → 0x24C82 → 0x2C5FF → ...`

Disasm of the innermost frame (`CreateDXGIFactory1`):
```
18004f1eb mov %rcx,%rbx ; andq $0,(%rcx) ; andq $0,0x8(%rcx)   ; zero the output object
18004f1f7 lea "csrsrv.dll",%rcx ; call *[GetModuleHandleA]
18004f20d jne 0x4f232                                          ; if csrsrv loaded, skip
18004f214 lea L"ext-ms-win-core-resource...",%rcx ; call *[LoadLibraryExW]
18004f22d call <FreeLibrary-if-nonzero>
18004f232 cmpq $0x0,(%rbx) ; je 0x4f26e
18004f26e mov $0x8000ffff,%ecx ; call throw_helper            ; E_UNEXPECTED fail-fast
```
=> dxgi's factory create fail-fasts with **E_UNEXPECTED (0x8000FFFF)** because an internal object
(`[rbx]`) stays NULL; the block resolves a Windows module/api-set (`GetModuleHandleA("csrsrv.dll")`
then `LoadLibraryExW("ext-ms-win-core-resource...")`). On Amni-Core those return NULL, so the
object isn't constructed. The wall is dxgi's dependence on the **Windows module/api-set environment**.

## Conclusion + next rung
The failing HRESULT comes from a dxgi-INTERNAL factory/adapter/display operation that makes NO
traced external call (consistent with v3.389: "WARP via DXGI needs real display-server/monitor
state Amni-Core doesn't provide"). To pin the exact `THROW_IF_FAILED` caller + the HRESULT value:
- NEXT: install our own IDT #BP (vector 3) handler (like the v3.370 IDT-hook) BEFORE the DX call,
  that walks the stack and prints return addresses + the helper's %ecx HRESULT → the exact failing
  dxgi op. Then satisfy that op (likely a display-output/IDXGIOutput enumeration).
- The helper 0x180028984 has many callers (0x2d66, 0x2e5e, 0x3588, 0x396c, ... ) — the stack-walk
  disambiguates which fired.
