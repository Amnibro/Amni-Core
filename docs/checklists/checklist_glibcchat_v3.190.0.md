# Checklist — v3.190.0: glibc renders a Claude-Desktop-shaped UI + threading diagnosis

- [x] Scan: threading = next Electron prereq (investigate); advance the visible GUI toward the actual goal (a Claude Desktop window)
- [x] Guardian council (docs/guardian_councils/guardian_council_glibcchat_v3.190.md) — unanimous: diagnose threading (don't force the crown jewel), ship the Claude-shaped UI
- [x] THREADING INVESTIGATED (glibcthread.c, glibc-dynamic pthread_create+join): `linux /glibcthread` loads glibc ld.so + enters main + pthread_create -> HANGS (no marker, no ENOSYS) -> DEADLOCK in the cooperative clone/futex scheduler (the thread-startup/join futex handshake isn't serviced for a raw pthread; node works via libuv's cooperative structure). CROWN-JEWEL-class concurrent-execution gap -> DIAGNOSED + DEFERRED, NO kernel edit (don't force it). glibcthread kept as a documented diagnostic prog (NOT in qreg -- it hangs)
- [x] NO kernel edit -> kernel byte-identical to v3.189
- [x] SHIP: glibcchat.c (glibc-dynamic via the glibclink recipe) -- a software rasterizer (rrect rounded-rect + over() alpha-composite + disc) renders a Claude-Desktop-shaped chat UI (Claude-orange gradient header + logo disc + "Claude"; assistant bubble "Hi! I am Claude." gray; user bubble "Hello!" orange; assistant bubble "How can I help?"; "Message Claude..." input bar), presents via the WM, text via efi_wm_text, marker via unbuffered write()
- [x] build.sh compiles glibcchat + glibcthread (glibclink recipe, MSYS2_ARG_CONV_EXCL='*'); build_all.sh stages both
- [x] qglibcchat.ps1 (serial, 56072) + qglibcchat_shot.ps1 (screenshot, 56074/56076)
- [x] Build: build_all (compiles+stages) + fetch_node (kernel byte-identical to v3.189)
- [x] VERIFIED `linux /glibcchat`: `glibcchat-17 glibc-renders-claude-desktop-shaped-ui ok` (serial) + SCREENSHOT (build/glibcchat.png): a "Claude" window with Claude-orange header + logo, chat bubbles, input bar
- [x] SCREENSHOT delivered to the maintainer
- [x] NO regression (NO kernel change): qglibcchat + qglibcgui + qglibc(gecho) + qnode True/True all green; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.189.0 -> 3.190.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = glibcchat is OUR Claude-shaped render demo; threading deadlocks in the cooperative scheduler = crown-jewel-class, deferred) + pushed origin/master
- [x] memory file updated
