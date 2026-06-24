# Real Apps on Amni-Core — committed targets 1-4 (2026-06-24)

Anthony's directive: deliver REAL APPS. Treat every "blocker" as a SOLVABLE BUG (wrong approach / more effort), NOT a wall. VERIFY blockers by BOOTING (do NOT trust the changelog). No "months / too hard / blocked" talk. Session-based usage — token cost is irrelevant. Stop getting sidetracked; commit to real output.

State: clean v3.533 (HEAD f171983), default boot green, qemu=0.

## Verified-by-booting facts (NOT from changelog)
- Kernel net stack FULLY works: boot NET-TEST resolves+HTTPS-fetches+renders example.com (qnettest.ps1, with `-netdev user -device e1000`).
- Amni-Browse (GFX_APP_BROWSER) renders live example.com via kernel net — WORKS (committed v3.533).
- clone3 threading fix (v3.531/532) makes glibc-threaded linux apps work (dillo DNS worker runs clean).
- Wine (g_wine_test=1): booted 2026-06-24 → INFINITE EXEC LOOP (169x `[execve /usr/bin/wine64] → [PPVM-EXEC fresh-CR3] → [PRELOADER-SKIP -> wine64]`). Appeared AFTER v3.527 (was ntdll-load+#PF before) → likely the clone3 change altered wine's clone3 fork/exec. SOLVABLE.

## TARGET 1 — Claude-Desktop-via-wine (Anthony's recurring hint)
- [x] FIXED the wine64 exec loop (v3.534). Verified by booting: NOT clone3 (gated off → still looped); cause = (1) PPVM-EXEC gave a FRESH CR3 per wine64 exec wiping the AS reservation; (2) PRELOADER-SKIP skipped the AS reservation entirely → wine64 re-execd the preloader forever. FIX: PPVM-EXEC runs single-CR3 (no fresh amni_new_user_cr3, efi_main.c:560) + DISABLED preloader-skip (linuxabi.c:132 `if(0&&eq)`) so the real preloader RUNS+reserves. Loop 170-205x → 1x.
- [ ] NEW blocker (verified by booting, g_wine_test=1): wine64-preloader RUNS then #PF — CR2=0xFFFFFFFF32102E20 (bogus high addr), RIP 0x3BBBE687 in the preloader image (ImageBase 0x33961000), write(P:0,W:1) to non-present page. RCX=0xFFFFFFFF00000020, R8=0xFFFFFFE0(-32). amni_lazy_pf saw it (`[pf c=ffff00000020 e=0]`) but couldn't map (bogus addr) → OVMF #PF. NEXT: trace the preloader's mmap/syscalls right before RIP 0x3BBBE687 — find which syscall return the preloader mis-uses as the bogus address (32-bit trunc/sign-ext suspected).
- [ ] Past the preloader: ntdll.so load → wineserver handshake → wineboot --init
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
