## r324 wineboot PE fill LIVE; LDR link regressed (2026-07-21)
- R324-WBOOT img=7b000: force-fill wineboot.exe PE at 0x140000000 via lx_pe_map_image when VA empty (mmap FIXED first, no early PF).
- PEB ImageBaseAddress=0x140000000; QIP ProcessBasic uses live TEB PEB.
- r324c LDR link_mod for wineboot/k32/kbase: OVMF #PF CR2=-0x38 (LIST_ENTRY) — reverted r324d (calls removed, def kept).
- VBox r324d: WBOOT+NLS KEEP+HB+UD-RET0 SPAWN; set_event=0; early NOSUICIDE c000007b remains even with WBOOT filled.
- Next: early c000007b root is NOT empty wineboot; probe PEB/process params or unix-side load status.
## r323 QIP image + soft raise ret (2026-07-16)
- r322 proved past KEEP (shared-zero fixed). Residual: HB wait then ud2 c000007b SPAWN-KILL.
- r323: ProcessImageInformation (QIP 0x25) real SECTION_IMAGE_INFORMATION for wineboot@0x140; ProcessCookie split to 0x24; PEB PebBaseAddress 0x1fff0000; PE log after NLS.
- r323b: on-demand ud2->xor eax,eax;ret (R323-UD-RET0) on private ntdll .text.
- VBox r323/b: KEEP+HB still; still SPAWN after raise site (soft-ret does not clear c000007b root). R323-QIP-IMG=0 (only null-buf QIP cls=25). set_event=0.
- Next: root early NOSUICIDE c000007b (pre-MAP) and/or what server wait needs (rd=0); avoid raise entirely.
## r322 NLS private-page (fix shared-zero corruption) (2026-07-16)
- Root of instant SPAWN after KEEP (r321b/c): NLSGLOB/KEEP wrote ntdll+0x99970 with CR0.WP off onto **shared RO zero phys** -> corrupted global zero page -> immediate kill.
- Shipped: lx_pe_priv_page() MAP_FIXED private COW-break before BSS0/NLSGLOB/KEEP writes; R322-UNMAP diag; restore UD-SKIP (no soft-ret on raise).
- VBox r322: R319-FNR@140 LIVE; R322-BSS0/NLSGLOB/UNMAP ub=nls/KEEP LIVE; **survives KEEP into HB wait (173x)** then R322-UD-SKIP c000007b SPAWN-KILL. set_event=0.
- Next r323: post-HB c000007b (invalid image) with preferred wineboot already mapped — imports/Ldr/main module validation.
## r321 VBox LIVE: wineboot@0x140 + UD2RET; post-NLS still kills (2026-07-16)
- Host free again (~34GB); VBox startvm works (r320 commit-limit was transient).
- r321 baseline: **R319-FNR-POOL va=140000000** LIVE; wineboot map_image_view=0 at preferred; IMAGE_NOT=0; OOM=0. MAP kernel32/kernelbase/ntdll-alias + NLSGLOB + KEEP.
- r321b: patch ntdll raise ud2 -> xor eax,eax;ret ([R321-UD2RET] at alias). Removes post-NLS #UD path; SPAWN-KILL now fires immediately after KEEP (no HB wait).
- r321c: CR0.WP-off for BSS0/NLSGLOB/KEEP/UD2 writes. Still dies right after R321c-NLS-KEEP (garbled SPAWN-KILL). set_event=0.
- Next r322: why guest dies on return from NLS unmap KEEP (near-null? exit path?); trace PE ret trampoline + first guest insn after 0xe0; soft-fail less aggressive on raise.
## r320 host unblock + boot-CR3 OVMF-alloc fix (2026-07-10)
- Host root: BOTH VM failures = ERROR_COMMIT_LIMIT (1455). VBox.log pgmR3PhysRegisterRamWorker 3GB chunk -> VERR_UNRESOLVED_ERROR; QEMU pc.ram same. Pagefile InitialSize=16MB (typo for 16384, max 16000) + ~27GB daemon commit. Durable fix needs Anthony elevated: Set-CimInstance Win32_PageFileSetting InitialSize=16384 MaximumSize=16384 + reboot. qemu_err320.txt was a hand-run `-tb-size` syntax error (modern: -accel tcg,tb-size=N), not OOM.
- QEMU rail was broken since r315 (r315-r318 verified VBox-only): DETERMINISTIC pre-NLS death (2 byte-identical 472KB captures). wineserver fast-path runs on BOOT CR3; map_free_area write-march 0x6801000+ (post len=0x6800000 EEXIST, past LOFORCE's len<=0x4000000 cap); each fault -> map_from_boot bails (boot CR3, :1182) -> amni_map_high -> amni_bs_ap -> cur==boot -> OVMF AllocatePages -> low-heap corruption (round-127 class) -> OVMF free-list walk derefs NULL-8 -> [NEST-PF c=fffffffffff8] -> DxeCore #PF death.
- Shipped: amni_bs_ap (BOTH static copies: efi_syscalls.c:615, efi_main.c:34) pool-serves SMALL (pg<=16) allocs on boot CR3 during wine test; 0x40-0x58 skip mirrored into efi_main copy. Big allocs (pool bootstrap) still OVMF. Backups v320. EFI 1742336.
- QEMU r320: NEST-PF=0, X64 Exception=0, PANIC=0, PFfail=0. 300s run ends mid-registry (open_key ActiveComputerNames); 600s run STILL WORKING at cutoff ([wcr /etc/localtime], wineboot timezone step). MFS-GROW cur=0x38397000 (~132MB/1GB pool). TCG too slow to finish wineboot in 600s — R317/318/319 markers not yet reachable on QEMU; need 1200s+ runs or VBox.
- Allocator audit (full, docs/checklists/checklist_r320_host_retest_v1.md item 6): every wine-path pool is bump-forward, munmap+amni_bs_fp leak by design; g_ws_pool 1GB shared source. NOT this crash's cause (pools ~10% used) but the ceiling on long sessions.
- Next: VBox r320 baseline regression check (CURSE-PATCH2 x5, one X64 Exception) + r319 markers + post-NLS c000007b root; QEMU rail now usable for long-run verification.
## r319 FNR high preferred wineboot (2026-07-10)
- Root: wineboot MAP_FIXED_NOREPLACE (fl=0x100022) at 0x140000000 returned ENOMEM; MH-FAIL2 then weak NOREPLACE pool (no force). Falls back to 7ffffe* IMAGE_NOT_AT_BASE.
- Shipped: high-VA NOREPLACE uses R311-style map_high + pool + map_phys_force ([R319-FNR-HI/POOL]); 
- Host retest blocked: VBox VERR_UNRESOLVED_ERROR; QEMU pc.ram / pagefile OOM. Code in tree EFI 1741312; retest when host free.
- Residual wall still expected until preferred wineboot proved: post-NLS c000007b; set_event=0.
## r318 NLS reseed on KEEP (2026-07-10)
- After R317d NLS-KEEP, re-seed ntdll+0x99970/0x99968 (R318-NLS-KEEP); stub PE wait nrs 0xe4/0x119 if hit.
- VBox r318: GLOB+KEEP LIVE; MAP×3 preferred/alias; WAIT-OK=0 (HB e4/119 are Linux-side, not PE); still ud2 c000007b SPAWN-KILL; set_event=0.
- Residual: pure-userspace abort after NLS (not missing PE wait stubs). Next: wineboot/import/c000007b root before maps + post-KEEP PE path.
## r317 post-NLS: gated ZP + NLSGLOB + NLS-KEEP (2026-07-10)
- VBox healthy; r316 wall: NLS → HB(e4/119) → ud2@6ffffffae6b8 stack c000007b → SPAWN-KILL; set_event=0.
- r314 QEMU: post-NLS #PF in RtlGetLocaleFileMappingAddress (ntdll+0x3a0e4) cr2 past SOI; r315 broad ZP at 7fff… poisoned free-scan.
- Shipped: R317 ZP gated to ntdll/pe_mod only; R317-TAIL; alias BSS0; R317c seed ntdll+0x99970/0x99968 after NLS; R317d refuse unmap of NLS base.
- r317b preferred ntdll@0x170000000 LIVE but dual-map (exec still @6ffffff*) — reverted to alias-only.
- VBox r317d: ALIAS+BSS0+NLSGLOB+NLS-KEEP; MAP preferred kernel32/kernelbase + ntdll alias; still HB→ud2 c000007b; set_event=0.
- Next: why wine aborts with c000007b after NLS-KEEP (imports/wineboot reloc/server wait); more PE after NLS → set_event.
## r314/r315 past c000007b #UD; heap live; PF ZP-first (2026-07-10)
- r314: fixed NtQueryVirtualMemory MBI; stash NLS base; 0x4d GetNlsSectionPtr; log PEB heap/Ldr.
- QEMU r314 (~3.83MB, grew past 3.38): **R314-PEB heap=4000000 ldr=b6a2afa0**; preferred MAP×3 + PROT + NLS; **post-NLS no #UD/c000007b raise**; wall became **#PF loop cr2=6ffffffef44c** (past ntdll SOI) with R305-BULK only (never mapped fault page).
- r315: high-VA not-present faults **map cr2 zero page first** (`R315-ZP2M/ZP4K`) then bulk free-scan.
- Next: prove R315-ZP on 6ffffffef; more PE after NLS → set_event.
## r312 Protect+NLS LIVE; c000007b still after NLS (2026-07-10)
- Root: PE syscall map from ntdll.dll — **0x78=NtProtectVirtualMemory** (was bare stub), **0x50=NtInitializeNlsFiles** (was mislabeled Protect PE-OK).
- Shipped: R312-PROT writes OldProtect=0x40, page-aligns base/size; R312/R312b-NLS returns mapped page (r312b copies mfs `locale.nls` sz=0xb939e).
- QEMU r312/b: preferred MAP×3 + PROT×6 (np=4/40 on kernel32/kernelbase) + NLS base; still **#UD @ 6ffffffae6b8 stack c000007b** immediately after NLS; set_event=0.
- Next r313: dual-ntdll (unix `6ffffff40000` vs PE `170000000`) / import fixup / build_module validation → set_event.
## r311c preferred PE base LIVE (2026-07-10)
- Root of MAP-EMPTY→low maps: MAP_FIXED at preferred ImageBase (0x170–0x178_000000) hit AllocateAddress fail then **unbacked return** (`memset`+return va) — PE writes vanished.
- Shipped: for FIXED+prot!=0+**va≥4GB**, try `amni_map_high` / pool / force; else `-12` (not unbacked). Low FIXED unchanged (identity). High map_high-fail also returns `-12` not ghost va.
- QEMU r311c: **R311-FIXED-POOL×3** at `0x178000000` / `0x174000000` / `0x170000000`; **R295-MAP at preferred** (kernel32/kernelbase/ntdll); **RELOC=0 MAP-EMPTY=0**; R310b apiset fill holds; still **#UD/c000007b after Protect** (nr=15/78/b/50); set_event=0.
- Next r312: post-preferred-map c000007b (import fixup / 0x78 stub data / dual-ntdll 6ffffff vs 170000000) → set_event.
## r310b apiset map_view FILL LIVE (2026-07-10)
- r309 residual: `load_apiset_dll … c0000482` — map_view at `7ffffe380000` size=0x10000 was **anonymous empty** (no MODLD; ntdll image path fills via mfs mmap).
- r310 too broad (filled early FIXED maps, stalled pre-VFORK) → **r310b**: only cowfork child + FIXED + len==0x10000 + high VA (`≥0x7ffffe000000` or `0x6…–0x8…`) + dest empty → copy mfs `apisetschema` PE → `[R310b-APISET-FILL]`.
- QEMU r310b (~3.38MB): **R310b-APISET-FILL×1** at correct VA; **load_apiset/c0000482/err:module = 0**; still R295-MAP×3 + R309-NOCLR×3; residual **#UD/c000007b** after Protect; set_event=0.
- Next r311: post-map c000007b (imports/build_module / preferred base / more Nt*) → set_event.
## r309 NOCLR — stop wiping PEB.Ldr after MAP (2026-07-09)
- Root hypothesis after r308b: post-MAP `lx_peb_clear_ldr()` + R306-TS0 emptied PEB.Ldr between kernel32/kernelbase/ntdll maps.
- Shipped: remove clear_ldr+TS0 from MAP success path (`[R309-NOCLR]`); fake LDR `Initialized=0`; backup v309; EFI 1734144.
- QEMU r309 (~3.38MB): **R309-NOCLR×3**, R295-MAP×3 MZ/PE stick, no R306-TS0, no R298-UNMAP. Still ends **#UD ud2 @ 6ffffffae6b8** stack **c000007b** after Protect. **set_event=0**.
- Residual walls (next r310):
  1. **apiset c0000482**: create_file+create_mapping+map_view=0 at `7ffffe380000` size=0x10000 but **no MODLD fill** (anonymous only; ntdll image path has MODLD). Schema never lands in the view.
  2. Post-3-PE-map **c000007b** likely follows missing apiset (api-ms imports) or build_module import fixup.
- Next r310: fill map_view/file content for section maps (mfs pread or force MODLD-style copy on apiset map_view) → past load_apiset → past c000007b → set_event.
## r307 PEB.Ldr null-Flink fixed — AMFS spin GONE (2026-07-09)
- Root of post-MAP AMFS spin: **PEB.Ldr lists had Flink=0** (not self-linked empty). Wine `find_existing_module` walks `entry=0` forever, garbage DllBase `0x1000` / `0x7ffffe37f890`.
- Shipped: `lx_peb_ensure_ldr()` — if Ldr missing/invalid, install `g_lx_fake_ldr` empty self-linked PEB_LDR_DATA; else repair null Flinks. Called on MAP + AMFS + PE entry.
- QEMU r307d: **R307-PEB-LDR**, **R307-AMFS=0** (spin dead), MAPOK then **R298-UNMAP** + **NOSUICIDE c000007b** + #UD. find_existing exits; `build_module`/load fails and unmaps.
- Next r308: why load_native_dll unmaps after clean find_existing (build_module status c000007b) — keep map, fix PE image validation/relocs/imports → set_event.
## r306 AMFS soft-fail; post-MAP find_existing spin (2026-07-09)
- r305 wall: `R299-AMFS r=c0000141` (pem miss treated as invalid image).
- Shipped: AMFS returns `STATUS_NOT_SAME_DEVICE (c00000d4)` not c0000141; dual-list LDR fix; MZ-drop; LDR node isolate clear; TS0; high-VA same-file try (REGRESSED: unmap good map → #UD c000007b — reverted).
- QEMU r306/f: child init_first holds; MAPOK + USTAMP; then **AMFS spin** `a=1000` / `a=7ffffe37f890` vs `b=178000000` (12x) — wine find_existing_module never finishes (circular/corrupt LDR or non-PEB walk). TS0+CLR fire but spin continues.
- Next r307: break find_existing spin (verify PEB Ldr vs WINE_MODREF; force empty match path without false SUCCESS; keep map alive) → imports/set_event.
## r305 child init_first LIVE (2026-07-09) — #DE hook + multi-shot bulk
- Root of post-VFORK silence: musl SYSV-hash `divl` with nbucket=0 → OVMF #DE (RIP ld-musl+0x36758); free-scan then looked like the wall.
- Shipped: `amni_de_install` vector-0 fixup (zero-divisor reg-form DIV/IDIV → rax/rdx=0, skip insn; Win64 RCX frame); multi-shot `[R305-BULK]` cursor (32×8GB ZP2M/fault).
- QEMU r305 (~3.4MB, 300s IDE): **R305-DE hook**, **#DE=0 Exception=0**, **VFORK-EXEC**, **002c: init_first_thread unix_pid=5 = 0** (pid=0028 tid=002c), open_mapping USD + get_handle_fd OK, create_key/create_mapping/map_view, **R295-MAP + R299-USTAMP/MAPOK**, init_process_done; killed=0 wine-client=0.
- Residual: `R299-AMFS … r=c0000141` (image map); init_cpu_info still 0xc0000002 on child; set_event=0; WINE64-TARGET=0.
- Next r306: fix AMFS/MapView image format (c0000141) → PE load past LDR → set_event / hellowin path.
## r303 free-scan ZP2M LIVE (2026-07-09) — NEST-PF eliminated
- r303a: **VFORK-EXEC** + **R302-ZP2M x40** (zero-page free-scan); **NEST-PF=0** (was 1); ISR-HB 13 (was 697).
- r303c batch 4095: pf after VFORK **52** (was 484@255); scan 0x17f…→0x119…; still mid-scan after 360s (no child init_first yet).
- Also: unix POLLIN data-first (`R303-FORCE-IN` path), pipe_live data-bypass, epoll re-scan.
- QEMU flaky pre-VFORK sometimes (stall after new_process). When path hits VFORK, free-scan is healthy but long.
- Next r304: finish free-scan faster (AS cap / bulk 1GB zero / longer run) → child `init_first` unix_pid=5 → R295-MAP.
## r302 free-scan ZP-first (2026-07-09) — code shipped, QEMU flaky
- r301b wall: child wine64 free-scan at `0x17fff…` one-page map_high/pool; **ZP-MAP2M=0**; NEST-PF.
- Shipped: high non-image not-present faults try **zero_ro2m/zero_ro first** (`[R302-ZP2M]`); ZP2M batch 255; pipe_live data-bypass on gen mismatch; epoll t=0 wine re-scan after g_pump (`[R302-EPREADY]`).
- QEMU: r301b had VFORK-EXEC; r302/r302c often stall after new_process (epoll) before new_thread — host timing. LOFORCE+R301-CPU still hold when path reaches them.
- Next: stabilize post-new_process reply wakeup; prove R302-ZP2M on free-scan; child init_first.
## r301b child VFORK-EXEC LIVE (2026-07-09) — QEMU
- **get_handle_fd(handle=0) INVALID is wine-correct** (token=0); same on VBox r298d. Not the wall.
- Wall was pre-fork stall: `init_cpu_info` status 0xc0000002 + weak main-thread epoll pump.
- Shipped: `/sys/.../cpu/{online,possible,present}` + `/proc/cpuinfo` stubs; PE SYSINFO LP/LPEX (cls 73/107); epoll pump `LX_NTH*4`.
- QEMU r301b (~564KB): **R301-CPU x2**, no init_cpu fail, open_mapping+new_process+new_thread, **VFORK-EXEC wineboot --init pid=5**, PRELOADER-SKIP, FORK-KEEP-PAIR, LOFORCE holds.
- Residual: child wine64 free-space scan **ISR-HB/NEST-PF** high VA (~0x17fd…); no child init_first yet; no R295-MAP/set_event.
- Next r302: tame high free-scan / nested PF so child reaches init_first_thread unix_pid=5.
## r300e LOFORCE: map_free_area FIXED (2026-07-09) — QEMU proven
- Root: wine map_free_area MAP_FIXED_NOREPLACE on identity-huge low VAs always EEXIST (r299c: 86k ws-mmap, 0 LOFREE).
- Shipped: `amni_map_phys_force` (split 1GB/2MB huge → 4K + pool); LOFORCE only FIXED/FIXED_NOREPLACE in band 0x1000000-0x20000000; guest `g_lx_guest_rsp` stack guard; NOREPLACE else EEXIST; **KUSD 0x7ffe0000 exempt**.
- QEMU r300e (~417KB): **[R300-LOFORCE] x5**, **map_free_area=0**, **MMAP-KUSD success**, **init_first_thread=0**, **open_mapping=0**, create_event/new_process/new_thread OK, **err=0**, no OVMF Exception.
- Residual wall: **get_handle_fd = INVALID_HANDLE** after new_process (child SCM) — past map_free. No R295-MAP/USTAMP/set_event yet on QEMU.
- Next r301: child get_handle_fd / SCM after new_process; PE MAP path; VBox when COM recovers.
## r299b unique PE TimeDateStamp (2026-07-09) — still VBox-blocked
- Wine `find_existing_module` only calls AMFS when LDR `TimeDateStamp` **and** `CheckSum` match the mapped image. Spin (File1=0/0x1000) implies stamp match + circular/junk list.
- **R299-USTAMP:** after MapView image load, patch mapped PE `TimeDateStamp` to unique `0xBEEFxxxx` and `CheckSum=0` so find_existing skips all LDR entries without AMFS (no LDR surgery).
- Keeps r299 LDR unlink + live GS as backup. EFI+img rebuilt. **VBox COM still hangs** (list vms / New-Object VirtualBox.VirtualBox timeout).
- Next: host unwedge VBox → serial for `[R299-USTAMP][R295-MAP]` with **zero/low AMFS** then set_event.
## r299 LDR unlink + live GS (2026-07-09) — VBox COM wedged mid-test
- Shipped: `lx_peb_fix_ldr` unlinks only DllBase&lt;0x10000 and breaks cycles (no full empty); live GS via RDMSR 0xC0000101; AMFS spin@6 re-runs fix; `[R299-MAPOK]` / `[R299-LDR-FIX]` / `[R299-AMFS]`.
- MAP path no longer calls fix_ldr (avoids post-map hang from aggressive rebuild).
- **Host:** VBoxManage hangs (list vms 30s timeout); taskkill VBoxSVC timed out. Need GUI open / Admin VBoxSDS / reboot before retest.
- Next: recover VBox → vbox_test 200s → look for R299-LDR-FIX then PE past AMFS (Protect/OPEN fi=1) / set_event.
## r298 AMFS / LDR (2026-07-09)
- Wine unix `NtAreMappedFilesTheSame`: no view → **STATUS_INVALID_ADDRESS (0xC0000141)**; same view → SUCCESS; else NOT_SAME_DEVICE.
- Track PE maps in `g_lx_pem[]`; AMFS uses that. Serial showed File1 alternating **0 / 0x1000** vs File2 **0x178000000** (hundreds of k calls) → looks like circular/junk PEB LDR walk in find_same_module.
- Emptying LDR stopped the spin but killed PE (no further syscalls). Rebuild-valid-only (DllBase>=0x10000) in tree; needs longer vbox proof.
- Preferred MAP still lands **r=178000000 img=63000**. set_event still 0.
- Next r299: prove LDR rebuild keeps ntdll; past find_same_module to Protect/second MAP; set_event.
## r295-r297 PE image map + reloc + AMFS wall (2026-07-09)
- r295: STAGE real PE DLLs (kernel32/ntdll/kernelbase/ucrtbase/apisetschema); OPEN/SECT/QSECT/READ/MAP with section image layout. MAP low (0x4020000 img=63000; 0x40a0000 img=295000) still c000007b without reloc.
- r295c: **PE base relocations** (DIR64/HIGHLOW) + ImageBase rewrite. Proven **[R295-RELOC d=...][R295-MAP ...]**. Forward-decl g_lx_ser/lxhex so map_image compiles.
- r296: NtTestAlert(0xda)/SetInformationProcess(0xc3)/more PE no-ops; APC queue log (Win ABI a2=fn). make_efi_disk **mmap** packaging (host commit OOM on 2GB bytearray).
- r296d: **preferred ImageBase map** works **[R295-MAP r=178000000 img=63000]** (no reloc). Then **NtAreMappedFilesTheSame (0xd) spin** (200k+ calls).
- r297: AMFS SUCCESS unblocks spin but wine **UnmapView** of fresh map (treats as duplicate). Smart AMFS shows args **File1=0/0x1000 vs File2=0x178000000** (junk low vs map) in tight loop.
- Residual: past MAP, AMFS compare loop or Ldr still yields **c000007b**; only one MAP (ntdll 2nd image not yet); set_event=0.
- Next r298: correct AMFS (why File1 is 0/0x1000 — wrong OA/module list?); keep map; map ntdll/kernelbase; imports/entry; set_event.
## r294 NOSUICIDE + low PE alloc (2026-07-09)
- TERM exit was **STATUS_NO_MEMORY (c0000017)** then after low-alloc **STATUS_INVALID_IMAGE_FORMAT (c000007b)**.
- Shipped: swallow self NtTerminateProcess **[R294-NOSUICIDE code=...]**; fake reg keys **[R294-KEY]**; token zero-fill **[R294-TOKEN]**; PE free-placement in low 2GB **[R294-LOW r=4000000...]**.
- Proven r294b: LOW allocs at 0x4000000/0x4010000; NOSUICIDE with c000007b; more OpenFile/CreateKey/QueryValue; no set_event.
- r294c PE dispatcher: OpenFile reaches DISP then spin on nr=c0000002 (dispatcher NOT_IMPLEMENTED feeds back as syscall id) + #GP; DISP rolled back.
- Residual: Ldr cannot load kernel32 (need real NtOpenFile/CreateSection/MapView with PE bytes, or working PE->unix dispatcher); map_free_area still fails 2MB in 0x10000-0x80000000 on unix side.
- Next r295: MapView that copies real kernel32.dll PE; or fix unix mmap free-area in low 2GB; set_event.

## r293 PE Nt* surface (2026-07-09)
- r292b wall: #SS after stub success on NtQueryValueKey; PE \syscall\ NT ids need real status/data.
- Shipped PE LSTAR surface: NtAllocateVirtualMemory (+COMMIT-only, ENOMEM check), Free, Close, OpenKey/File/CreateKey->OBJECT_NAME_NOT_FOUND, QuerySystemInformation (cls logged), QueryInformationProcess (arg fix: class=rdx), QueryVirtualMemory, RaiseException stop, TerminateProcess.
- Proven: NTAVM st=0, COMMIT, SYSINFO cls=0x3e8, QIP cls=0x25, QVM, no unsafe_heap, no #SS/#GP from empty buffers.
- Child PE still **NtTerminateProcess** then **NtRaiseException** during Ldr (before kernel32/set_event). Parent continues (VFORK-EXEC wineboot, map_free_area errors).
- Residual: PE Ldr aborts; need real PE->unix dispatcher or richer registry/NLS/apiset; set_event=0.
- Next r294: keep child alive past TERM (why Ldr exits) or wire dispatcher at 0x7ffe1000 correctly for full Nt*.

## r292 PE syscall path (2026-07-09)
- Root of PEB.ProcessHeap=0 / heap handle 0: PE ntdll stubs use Linux \syscall\ with **wine NT ids**; id 0x0b=NtAllocateVirtualMemory collides with Linux munmap=11. USD flag 0x7ffe0308=0 so PE always takes syscall path; 0x7ffe1000 holds dispatcher (disp=8b266640).
- r292: PE-SYS trampoline to wine dispatcher â†’ 228k spin on NtAssignProcessToJobObject (0xe).
- r292b: direct **NtAllocateVirtualMemory** (0xb/0xc) via sys_mmap + stub STATUS_SUCCESS for other PE syscalls.
- Proven: **[R292-NTAVM r=... st=0]** x11, **unsafe_heap=0**, LPF=0, PE-SYS diversity (0xb/0x9e/0xe/0x15/...).
- Residual: only ~30 PE-SYS then stall; set_event=0; need real PEâ†’unix dispatcher or more Nt* stubs (Protect/Query/MapView/etc).
- Next r293: fix dispatcher trampoline or expand PE Nt* coverage â†’ loader kernel32 â†’ set_event.

ï»¿## r291 ARCH_SET_GS + NOSUSP (2026-07-09)
- Root of RSP=0 #PF after WAKESEL: `call_init_thunk` does `arch_prctl(ARCH_SET_GS, teb)` + `ARCH_GET_FS`; case 158 only handled SET_FS (0x1002). SET_GS/GET_FS were silent no-ops.
- Shipped: ARCH_SET_GS (0x1001) via IA32_GS_BASE MSR 0xC0000101; ARCH_GET_FS (0x1003); ARCH_GET_GS (0x1004); sticky GS re-apply after syscalls.
- Proven r291: **[R291-SET-GS teb=1e0000 self=1e0000 peb=1f0000 heap=0]**, **[R291-GET-FS v=180005ffb28]**, **zero LPF-ENTRY / zero RSP=0** (crash eliminated).
- r291b: re-enabled client **[R291-NOSUSP]** (force suspend=0) so wait_suspend skipped; WAKESEL not needed; still no #PF.
- Residual: PE path hits **err:heap:unsafe_heap_from_handle Invalid handle 0** (PEB.ProcessHeap still 0 at SET_GS; heap never created). set_event=0. load_apiset c0000482 remains.
- Next r292: PEB ProcessHeap / LdrInitializeThunk bring-up after GS; apiset c0000482; reach set_event.

## r290 initpark+wakesel+teb (2026-07-09)
- Dropped pure NOSUSP; keep suspend=1 then **R290-INITPARK** (yield parent) + **R290-WAKESEL** (select PENDINGâ†’SUCCESS+signaled=1) so wait_suspend returns.
- **R290-TEB sb=7ffffe390000 sl=7ffffe192000** â€” stack already valid (no FIXSTACK).
- Proven: INITPARK, VFORK, WAKESEL, select after init, no REEXEC gate issues partially.
- Residual: after WAKESEL same **#PF RSP=0 RIP=8b2699e6** in call_init_thunk path; set_event=0.
- Next r291: crash in signal_start_thread / NtSetContextThread / pLdrInitializeThunk after wait_suspend.

## r288 resume after init_process_done (2026-07-09)
- Root: parent stuck in VFORK-EXEC spin (child never parks); CREATE_SUSPENDED thread waits resume after init_process_done suspend=1.
- Shipped: early VFORK return path (R288-VFORK proven in r288b), NOSUSP attempt on REQ_init_process_done reply, wait4 spawn_exec reap, RLOOP yield park, linuxabi -O1 for wine diags.
- Residual: child still init_process_done suspend=1 + select PENDING; NOSUSP not firing (last_ws_req race); set_event not yet.
- Next r289: force client-side ignore of suspend / wake wait_fd after init_process_done; ensure parent get_new_process_info+resume.

Ã¯Â»Â¿
## r287b PE map + init_process_done (2026-07-09)
- PE-HI-POOL maps wine PE images; ntdll map_image_view=0; init_process_done OK; wall: select PENDING (need resume/set_event).


## r286 RPL-FILL cap (2026-07-09)
- FILL budget 40Ã¢â€ â€™10000 so PE get_mapping_info variable data reaches reply_data. Retest pending VBox recovery.


## r285 create_mapping mfs dup (2026-07-09)
- mfs dup enables SEC_IMAGE create_mapping. PE get_mapping_info works. Wall: PE mmap + registry prefix.

## r284 wineboot path (2026-07-09)
- Child mfs open now cache_real from FAT; wineboot PE preloaded + dual-mfs under dosdevices/c:
- Wall was NO_SUCH_FILE Ã¢â‚¬â€ now create_file OK. Next: create_mapping INVALID_HANDLE after open.


## r272 WINESERVERSOCKET (2026-07-09)
- FORK-KEEP-PAIR socketpair; env copy+inject WSS; SCM stdio. Child init_first pid matches new_process. Wall: post-init hang.

## r268 #UD revert spawn (2026-07-09)
- Revert spawn-on-wine high_alloc; keep always-fdtab. PEER=0; gen1-6; EAGAIN wall.

## r269 unique getpid (2026-07-09)
- getpid/gettid from pend tid; child init was killed on duplicate unix_pid=1.

## r270 self_pid + vfork run (2026-07-09)
- Preserve tid across kill_sibling; child init_first unix_pid=5. Residual bad thread id kill.

## r271 send_fd tid0 (2026-07-09)
- Zero wine send_fd.tid on SCM; child init_first+open_mapping live.


## r275 child open_mapping (2026-07-09)
- ntdll wait_reply: skip variable second-read after RPL-FILL (0x33a86 xor esi,esi). Child 002c init_first+open_mapping live.
- Wall: virtual_map_user_shared_data / USD section status 0x014c8664 after open_mapping=0.

## r276 USD stash poison fixed (2026-07-09)
- FILLÃ¢â€ â€™clear stash (no TAKE poison). USD client status 0x014c8664 gone. Child still stalls post-init_first before open_mapping.

## r277 stash header + r277b fork idx (2026-07-09)
- Header read clears stash; FILL stashes. kill_sibling keeps forkstyle identity. Child still dies after clean init_first.

## r278 fdtab CR3 match + no write-0 (2026-07-09)
- partial write 0 fixed; child still EBADF on request_fd after init_first.

## r279 fdgrp TID match + recover (2026-07-09)
- Child survives init_first without EBADF/ENOTSOCK. Wall: recvmsg EAGAIN on SCM socket.

## r280 SCM pump + fd collision (2026-07-09)
- RMSG-WAIT pump; request_fd lost when reply_pipe reuses same number after fdtab switch.

## r281 hard-pin UNIX + child open_mapping (2026-07-09)
- g_fd_unix_pin prevents request_fd reuse. Child 002c open_mapping USD OK. Wall: get_handle_fd/SCM after OM.

## r282 post-OM (2026-07-09)
- Child USD open_mapping OK. Next write req=0 (zeros) Ã¢â‚¬â€ get_handle not reaching server.

## r283 get_startup_info (2026-07-09)
- Userret CR3/FSBASE + large FILL. Child reaches get_startup_info. Wall: wineboot.exe path missing in prefix.

















