# Real Apps on Amni-Core — committed targets 1-4 (2026-06-24)

Anthony's directive: deliver REAL APPS. Treat every "blocker" as a SOLVABLE BUG (wrong approach / more effort), NOT a wall. VERIFY blockers by BOOTING (do NOT trust the changelog). No "months / too hard / blocked" talk. Session-based usage — token cost is irrelevant. Stop getting sidetracked; commit to real output.

State: clean v3.537 (HEAD d403036), default boot green, qemu=0.

## ⚠️ WINE #PF — INVESTIGATION RESET (2026-06-24). PRIOR ANALYSIS NOT TRUSTED.
Anthony rejected my analysis (correctly): it flip-flopped (race → deterministic → "Heisenbug/needs-gdb") and leaned on POLLUTED single-char serial markers (`!`=0x21 / `@`=0x40 counts were unreliable — those bytes appear all over the serial). DISCARD every "why" conclusion below this build. Re-investigate from scratch, rigorously.

RELIABLE FACTS ONLY (distinctive `[pf c=` log + the OVMF dump):
- Wine (g_wine_test=1) reaches ntdll, does a long mmap/munmap reservation walk, creates `[lazy region @0x100000000000]`.
- Exactly ONE fault reaches amni_lazy_pf and logs: `[pf c=0x320b2523 e=3]` (musl ld.so region; the v3.536 huge-page COW split handles it).
- Then OVMF #PF and halt. The OVMF dump: CR2=0x100000100000 (inside the lazy region), ExceptionData=0x2 (W:1 P:0 = WRITE to NOT-PRESENT), RIP=0x31F7B567 (ntdll), RCX=0x320B2523, RDI=0x100000000000, CR3=0x3F801000.
- There is NO `[pf c=0x100000100000]` — so this 2nd fault does NOT reach amni_lazy_pf's first log line.

UNVERIFIED — investigate, do NOT assume:
- Does amni_lazy_pf_isr (gate 14) even fire for the 2nd fault? (Confirm with a DISTINCTIVE marker.)
- Is the IST actually used (frame on IST stack vs app stack)? Is TR loaded? Did gate[4]=1 take?
- Is amni_map_high ever called for 0x100000100000, and what does it return?

RIGOROUS PROTOCOL (do this first next session):
1. Use DISTINCTIVE, grep-unique markers — NEVER single chars. e.g. ser-puts `<ISRENT>` at ISR entry (raw, pre-push), `<PUSHOK>` after the 10 pushes, amni_lazy_pf already prints `[pf c=`, wrap the amni_map_high call with `<MH cr2=%x r=%d>`, wrap amni_cow_fault with `<CF r=%d>`. Also print TR (str) + gate[4] once at install to confirm the IST.
2. Boot wine ONCE; extract the exact ordered sequence between `[lazy region` and the OVMF dump. The trace shows UNAMBIGUOUSLY where the 2nd fault dies. No inference from counts.
3. Only then hypothesize + fix. Verify by booting.
NOTE: huge-page COW split (v3.536) IS a real committed fix. IST/TSS (v3.537) installs clean + default-boot-green but its effect on wine is UNVERIFIED (the marker data that "confirmed" it was polluted).


## Verified-by-booting facts (NOT from changelog)
- Kernel net stack FULLY works: boot NET-TEST resolves+HTTPS-fetches+renders example.com (qnettest.ps1, with `-netdev user -device e1000`).
- Amni-Browse (GFX_APP_BROWSER) renders live example.com via kernel net — WORKS (committed v3.533).
- clone3 threading fix (v3.531/532) makes glibc-threaded linux apps work (dillo DNS worker runs clean).
- Wine (g_wine_test=1): booted 2026-06-24 → INFINITE EXEC LOOP (169x `[execve /usr/bin/wine64] → [PPVM-EXEC fresh-CR3] → [PRELOADER-SKIP -> wine64]`). Appeared AFTER v3.527 (was ntdll-load+#PF before) → likely the clone3 change altered wine's clone3 fork/exec. SOLVABLE.

## TARGET 1 — Claude-Desktop-via-wine (Anthony's recurring hint)
- [x] FIXED the wine64 exec loop (v3.534). Verified by booting: NOT clone3 (gated off → still looped); cause = (1) PPVM-EXEC gave a FRESH CR3 per wine64 exec wiping the AS reservation; (2) PRELOADER-SKIP skipped the AS reservation entirely → wine64 re-execd the preloader forever. FIX: PPVM-EXEC runs single-CR3 (no fresh amni_new_user_cr3, efi_main.c:560) + DISABLED preloader-skip (linuxabi.c:132 `if(0&&eq)`) so the real preloader RUNS+reserves. Loop 170-205x → 1x.
- [x] BYPASSED the preloader entirely (v3.535): added `WINELOADERNOEXEC=1` to the 3 linux env arrays (linuxabi.c 399/420/463) — wine's own marker telling the loader "preloader already ran, don't re-exec". Result: NO preloader exec, NO loop, NO preloader #PF; wine64 runs EXTENSIVELY (199KB syscalls) and reaches `[lazy region @0x100000000000]` then ntdll — the deepest wine has gotten. (So the preloader #PF / preloader-skip / single-CR3 saga was all sidestepped.)
- [ ] CURRENT deep blocker (verified by booting): ntdll #PF. RIP 0x31F7C567 (in ntdll), writes to CR2=0x320b3523 (musl-ld.so region @base 0x3205D000, which is 2MB-HUGE-PAGE mapped), write-protect fault (e=3). ROOT: `amni_cow_fault` (efi_syscalls.c:719) only handles 4KB COW — for a HUGE-PAGE PDE (e&0x80) it copies just 4KB + remaps the PDE to a 4KB alloc while KEEPING the 2MB huge bit (line 730) = corruption; and if the huge-page isn't COW-marked (bit9) it bails → OVMF. FIX: handle huge-page write-protect faults by SPLITTING the 2MB huge page into a 4KB PT + COW/make-writable the faulting 4KB page (the v3.527/528 "post-fork #PF" — re-diagnosed cleanly, it's a HUGE-PAGE-COW bug, NOT the "race/corruption" the old changelog guessed).
- [x] FIXED the huge-page COW (v3.536): amni_cow_fault now splits a 2MB huge PDE into a 4KB PT + COWs the faulting page. VERIFIED: the 0x320b3523 fault is serviced, ntdll's copy proceeds — the fatal fault MOVED FORWARD to CR2=0x100000100000 (the dest, in the lazy region).
- [ ] CURRENT blocker: ntdll's copy writes to the lazy region 0x100000000000 (RIP 0x31F7C567, rep-movs to RDI=0x100000000000). The write fault at 0x100000100000 does NOT route to amni_lazy_pf (no 2nd `[pf c=]`) → straight to OVMF. This is the documented "IDT #PF hook services ONE fault then the next high fault bypasses it." FIX: make the IDT #PF hook (amni_lazy_pf_isr, efi_syscalls.c:756+) re-arm / handle MULTIPLE consecutive faults — OR ensure the lazy-region demand-map (amni_map_high) doesn't itself nest-fault. Verify by booting.
- [x] Added IST/TSS for the #PF handler (v3.537): amni_lazy_pf_isr pushed onto the faulting app's stack → a bad/COW'd RSP double-faulted before amni_lazy_pf ran. FIX: TSS + IST1 (32KB) via a fresh GDT + gate-14 IST=1 (amni_lazy_pf_install). Installs clean, default desktop green.
- [x] FINDING: wine's post-ntdll #PF (COW write to lazy region @0x100000000000) is a NON-DETERMINISTIC RACE — the IST shifted the fault addr (0x320b3523→0x320b2523), confirming diagnostics MOVE the bug. Build/boot iteration CANNOT crack it.
- [ ] WINE NEXT (needs the right tool, not iteration): gdb-stub single-step — boot QEMU with `-s -S`, attach gdb, break at the ntdll rep-movs (RIP ~0x31F7xxxx), single-step the COW/lazy-region fault to see the exact corruption. This is the documented path for this race. (Deferred — pursue in a focused gdb session.)
- [ ] Past the #PF: ntdll fully loads → wineserver handshake → wineboot --init
- [ ] 128TB AS reservation (v3.527 fix exists) → wineserver handshake → wineboot --init
- [ ] DirectX shunt (real d3d11/dxgi load — directx_shunt memory) for the GUI
- [ ] Stage + launch Claude Desktop (or a minimal Electron/Win GUI app) → render a window
- tools: scripts/qwine_boot.ps1 (g_wine_test=1, 1GB, serial)

## TARGET 2 — Richer Amni-Browse (make the WORKING native browser visibly great)
- [ ] amni_browse_fetch currently strips ALL tags → text only. Add structure: headings/paragraphs/links/lists with formatting
- [ ] Render images (PNG/JPEG via a decoder → gfx blit)
- [ ] Basic CSS layout (block/inline, colors)
- gBrowseText/GFX_APP_BROWSER render path: efi_main.c amni_browse_fetch (2035) + case GFX_APP_BROWSER (6312)

## TARGET 3 — Amni-Mail (build the unbuilt specified client)
- [ ] Add GFX_APP_MAIL (new dock app) + gMailText
- [ ] IMAP (TCP 143/993) fetch via kernel net (amni_net_sock_*) — list + read messages
- [ ] SMTP send (587/465)
- [ ] needs a test account (ask Anthony for creds, or a local test server)

## TARGET 4 — Steam (hardest — 32-bit Linux runtime)
- [ ] i386 ELF exec (steam_i386 memory: rung1 done — loader maps steam bootstrap)
- [ ] low-4GB alloc → int 0x80 i386 syscall table → 32-bit glibc → first light

## Workflow per edit: backup originals to backups/, build via `bash scripts/build_efi.sh`, boot+verify (qguiapp/qwine_boot/qnettest), NEVER leak qemu (kill+confirm 0), update changelog. Default boot must stay green.
