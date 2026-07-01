# D3D9 REF device path — forensic map (Steam/DirectX track)

Status as of v3.397: `Direct3DCreate9(32)` returns a REAL `IDirect3D9` COM factory on Amni-Core
(0 faults), `GetAdapterCount()==1`, but `IDirect3D9::CreateDevice(D3DDEVTYPE_REF)` returns
`D3DERR_NOTAVAILABLE` (0x8876086A). This doc pins exactly why, from disasm of the real
`d3d9.dll` (ImageBase 0x180000000) + the live serial trace.

## Reproduce
- Flag `g_d3d9_test=1` in `src/kernel/efi_main.c`, `bash scripts/build_efi.sh`,
  `cp build/BOOTX64.EFI build/efi_boot/EFI/BOOT/`, `powershell scripts/qd3d9.ps1`.
- Serial: real factory @0xBBFBC040, GetAdapterCount=1, CreateDevice(REF) hr=0x8876086A dev=NULL, 0 faults.

## Live trace (Direct3DCreate9 factory init)
d3d9 issues these `D3DKMTQueryAdapterInfo` types (QAI type/size), all serviced by
`giants/win32_display.c::dp_D3DKMTQueryAdapterInfo`:
- 0x01 UMDRIVERNAME (0x20c=524 = DWORD Version + WCHAR[260]) — currently returns EMPTY name
- 0x0d DRIVERVERSION (4), 0x0f ADAPTERTYPE (4, =0x7 Render|Display|Software), 0x1e PHYSICALADAPTERCOUNT (4, =1)
- 0x16 WDDM_1_3_CAPS (4), 0x13 DIRECTFLIP (4), 0x2d MPOKERNELCAPS (4), 0x3c ADAPTER_UNIQUE_GUID (0x50) — currently ZEROED
- CreateDevice(REF) itself issues NO further external call before returning NOTAVAILABLE → the
  failure is a PURELY INTERNAL d3d9 check against its cached adapter format-caps table.

## The format-caps table (the wall)
Builder/annotation function: **VA 0x1800070a9** (RVA 0x70a9).
- Reads old table at `adapter+0x168` (VA 0x180007178), frees it, allocates+populates a new one.
- Entry stride = **0x78 bytes**. Per-entry fields seen in the annotation loop:
  - `+0x54` usage/type DWORD (compared to 0x200000, 0x2000)
  - `+0x58` **D3DFORMAT** (switch on 0x49/0x4b/0x4d/0x4f/0x17/0x23 …)
  - `+0x5c` mode/sub count
  - `+0x60` **caps flags** DWORD (OR-set: 0x10, 0x110, bit 0xb, 0x800/0xC00 masks …)
- Stores final table at **RVA 0x7751**: `mov [r14+0x168]=base(rbx)`, `[r14+0x160]=count(r11d)`,
  `[r14+0x178]`, `[r14+0x174]`.
- Consumed by CheckDeviceType/CreateDevice via reads of `adapter+0x168` (e.g. VA 0x180004bcf).
  If base/count is garbage/zero → no format matches the requested REF mode → 0x8876086A.

## Root cause — UMD/D3DKMT path RULED OUT (v3.398, hard evidence)
Hypothesis was "UMD-fed via D3DKMT." DISPROVEN: implemented the full traced `D3DKMT*` surface
(~90 fns, giants/win32_display.c) so any call logs `KMT:<name>`. On a full REF run **NOT ONE
`KMT:` line fires** — d3d9 only `GetProcAddress`'s `D3DKMTCloseAdapter`/`EnumAdapters2`/
`QueryAdapterInfo` and never calls `CreateDevice`/`Escape`/`Render`/etc. during the REF
format-table build. So the REF format table is built from d3d9's **internal/static** format
list (annotated with caps derived from QAI flags), NOT from a kernel/UMD enumeration.
Implementing D3DKMT eliminated the ~90 `WIN-MISS` (clean DX surface) but did not move the hr.

The table at `adapter+0x168` is still garbage because the **builder (0x1800070a9) is gated** and
either never runs or runs against bad inputs. Consumer at ~0x180004b80 reads `+0x168` and calls
helper `0x18003ff70` repeatedly — `0x18003ff70` is the central per-format helper (also called from
the builder), the next thing to decode.

## v3.399 — root cause narrowed to TWO empty internal tables
Probed the IDirect3D9 vtable methods before CreateDevice:
- `GetAdapterDisplayMode` (vtbl[8]) → hr=0, W=1024 H=768 **Hz=60 Fmt=22** — adapter seen correctly.
  (Setting DM_DISPLAYFREQUENCY in the EnumDisplaySettings shim's dmFields took Hz 0→60, proving
  EnumDisplaySettings IS the current-mode source.)
- `GetAdapterModeCount` (vtbl[6], fmt=22) → **0**, and makes **ZERO external calls** when called →
  the enumerable mode list is **cached-empty**, built/skipped purely internally (not from
  EnumDisplaySettings, not from D3DKMT). Multi-mode EnumDisplaySettings (6 modes) did NOT change it.
- `CheckDeviceType` (vtbl[9]) → **faults** walking the empty format-caps table at `adapter+0x168`.
- Dropping the ADAPTERTYPE Software bit (0x7→0x3) changed nothing — not the gate.

Table lifecycle decoded: builder **0x1800070a9** (the only populator of `+0x168`/`+0x160`),
destructor **0x180004b40** (frees `+0x168`/`+0x178`), helper **0x18003ff70 = free()**.
=> The wall is precisely: **d3d9's caps-table builder (0x1800070a9) never runs (or runs empty)**
for our synthetic adapter. Both the format-caps table and the mode list are gated on the same
unmet internal init condition.

## v3.411 — BLOCKER NAMED: the format table is fed by the GDI32 DirectDraw HAL (DdEntryNN)
Traced the caps-table builder's data source (corrects the v3.398 "internal/static" guess):
- builder entry = **0x1800070a4** (called from 7 sites). At 0x180007192 it calls **0x180008688**
  to get the format/mode COUNT, then `testl %eax,%eax` — count 0 -> table left empty.
- 0x180008688 (count-getter): if a global flag [0x18019d574]==0 AND obj field 0xf8 != 4, it does
  `mov (%rcx),%rcx ; call *[0x18014e610]` where IAT slot 0x14e610 = **GDI32!DdEntry43** (a
  DirectDraw HAL ordinal). (If 0xf8(obj)==4 it returns count=1 WITHOUT DDraw — an alt path.)
- So d3d9 REF's adapter format-caps come from the **legacy DirectDraw HAL** (GDI32 DdEntryNN
  ordinals: DdEntry43/44/50/46/24/12/9/26 are imported), NOT D3DKMT, NOT a static list.
  Amni-Core doesn't implement DdEntryNN -> they bind to win_unimpl -> DdEntry43 returns 0 ->
  count 0 -> empty table at adapter+0x168 -> CheckDeviceType faults / CreateDevice = NOTAVAILABLE.
- NEXT (deep): implement the GDI32 DirectDraw HAL surface (DdEntryNN) d3d9 REF uses -- start with
  DdEntry43 returning a real format/mode count + the common D3DFMT list -- to populate the table.
  These are undocumented GDI32 ordinals; their contracts must be RE'd from d3d9's call sites
  (object field layout @0xb0/0xe0/0xf8/0x168). OR force the 0xf8==4 alt path (count=1, no DDraw).

## Next rungs (ordered)
0. (v3.400) Find the CALLER + GATE of builder 0x1800070a9 — why it's skipped/empty. AND run the
   d3d11+WARP path head-to-head (g_dx_test) now that the D3DKMT surface + display shims are in —
   WARP is a true software rasterizer and may reach pixels without d3d9's display-table gating.
1. Implement the `D3DKMT*` GDI32 thunk surface (create/query/escape) with correct NTSTATUS +
   output-handle fill — shared prerequisite for d3d9 REF AND d3d11 WARP. (this iteration)
2. QMP RIP-sample CreateDevice(REF) to pin the exact populate fn (candidate VA 0x18003ff70) and
   confirm whether it walks D3DKMTEscape→UMD or a QAI format-list type.
3. Feed a valid software-REF format list (REF supports the common D3DFMTs: A8R8G8B8=21,
   X8R8G8B8=22, R5G6B5=23, D-formats) so the table populates → REF device validates.
4. Then CreateDevice(REF) → real software device → render + blit a frame.
