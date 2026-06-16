# Guardian Council: Glassy Modern Linux UI (top-tier clean frosted desktop) v3.282.0

Date: 2026-06-15
Task: Massively improve amni-core's native interface (gfx desktop + compositor + wm decorations for X clients) to feel like premium glassy CSS on a top modern Linux DE (GNOME/KDE/Plasma with acrylic blur, mica-like frosted panels, soft elevation, clean minimalism).

## Attendees / Perspectives
- **Architect**: System design, long-term coherence, style tokens, composability.
- **Sentinel**: Safety, perf, compat, invariants, no-regress on hit-tests / X protocol / existing binaries.
- **Scholar**: Research taste — what actual top-tier Linux (current GNOME 46/47 blur, KDE 6 KWin acrylic, elementary, Pop Shell) + CSS backdrop-filter glass do right; pick concrete aesthetics.
- **Engineer**: Impl details — how to ship dense C (no comments, no blanks per code rules), integrate blur/frost into gfx + compositor + wm, vector/ternary/min-line edits, test trace.
- **Pathfinder**: Exploration — future paths (GPU accel, richer anim, icon themes, CSS-like declarative skins), quick wins vs big bets.

## Proposals

**Architect**:
Propose a small `glass_style_t` token bag (radius, blur_passes, tint_rgba, border_alpha, shadow_layers, accent) lived in theme.c + gfx.h.
gfx_glass_panel / gfx_glass_title / gfx_glass_dock become the single draw sites; every bar/menu/win routes through them.
Add 2-3 elevation levels (dock z low, menus mid, active win high).
Update wallpaper + desktop icons + start/ctx for material depth.
This gives "CSS component" feel: one place to tune the whole glassy language. Future declarative skins easy. Cost: one new small struct, zero public API break for callers.

**Sentinel**:
Non-negotiable: existing hit-test rects (titlebar 28px, button zones, dock 40px, resize grip) stay pixel-identical or additive only so X apps + wm* tests + drag/snap/click paths don't regress.
Blur must stay bounded (max 3-4 passes, scratch reuse, no new per-frame alloc in hot path).
Keep all three themes (Amni/Win11/Nix) working; new glass is the default "glass" skin but falls back gracefully.
Measure: boot_smoke + test_kernel compositor suite + qxeyes/qdock/qwmdock etc must stay green; before/after screenshots in build/.
No new deps, pure CPU/GOP path. If perf tanks on 1080p+ we cap passes per layer.

**Scholar**:
Studied references (GNOME libadwaita blur + rounded 12px + subtle noise, KDE Plasma 6 "frosted" with 18-32px blur + 0.6-0.8 opacity dark tint + bright 1px rim, macOS vibrancy, CSS `backdrop-filter: blur(20px) saturate(180%)` + `background: rgba(20,20,28,0.65)`).
Prescription for Amni: deep charcoal-rgb(18,17,22) base with 160-200 blur-equivalent (via 3-4 box passes + tint), 0.55-0.7 alpha glass, warm-Amni orange accent kept but desaturated for class, 10-14px radius everywhere, 2-3 layered soft shadows (farther + softer for elevation), 1px highlight rim on top/left for "glass catchlight".
Dock and top-of-title get stronger frost than body. Text always high-contrast with subtle drop. Wallpaper deep aurora/nebula kept but slightly darker so glass pops. Icons get soft rim + slight lift on hover. Overall: "expensive Linux laptop" not toy.

**Engineer**:
Will obey code rules 100%: zero comments in shipped .c, no blank lines anywhere, ternary for every branch possible, single import block top, min total lines even if dense.
Plan: 
1. Backup gfx.c compositor.c wm.c efi_main.c efi_syscalls.c desktop.c theme.c wallpaper.c
2. In compositor.c: upgrade layer_blur to better approx (wider 5-tap h then v, or two-radius), add amni_fx_frosted_glass helper (blur + tint + optional rim) usable by callers; export scratch helpers.
3. In gfx.c: delete comments/blanks; replace all if/else with ?:, add glass helpers (glass_fill_round, glass_title, glass_dock_bar, glass_menu) that sample current bb for backdrop, call compositor blur or local fast blur, overlay tint, rim, content. Overhaul gfx_win_draw / gfx_taskbar / gfx_start_menu / gfx_desktop to route through new glass paths + modern metrics (consistent 12r, stronger accent line only as rim).
4. Sync wm.c + efi_syscalls wm_draw paths for X-decorated clients to use identical glass primitives (so real xcalc/xeyes/sdl windows look same class as native).
5. Tweak theme defaults to Scholar glass values while preserving id==0/1/2.
6. Add 1-2 visual QA tests in tests/test_kernel.c (already has glass smoke).
Result: dense, fast, one-look language across entire desktop + all X windows.

**Pathfinder**:
Short term: the above Engineer path + one new wallpaper mode "glassmorphic" (subtle grid noise under the blurs).
Medium: expose a tiny "css" hook in settings so future userland can request style tokens; wire icon_theme.c + current gfx_draw_icon for vector-ish modern icon set (simple line icons instead of blocky).
Long: when GPU path lands, replace box blur with shader equiv for real 20px+ radius + noise at 60fps; add micro anims (title accent fade, dock hover scale via lerp frame) behind feature flag.
Risk: don't over-animate now (CPU cost); the win is the static glassy material first. Also explore using the new compositor for the entire backbuffer (layer the desktop wallpaper + dock + windows as layers) so frost "just works" without per-primitive sampling hacks.

## Deliberation + Majority Decision
All five agree the UI must jump from "nice orange WM with basic round+shadow" (current v3.200 glass chrome) to "this belongs on a $2k Linux laptop running latest GNOME/KDE".
Architect + Engineer + Scholar + Pathfinder align on introducing unified glass primitives + heavy but bounded blur + Scholar palette.
Sentinel agrees provided hit/compat/perf guards and theme fallback.
Tie on "how much to push compositor as full backbuffer vs per-primitive": 3-2 for "hybrid — use compositor where cheap (menus, dock, title frost), keep direct fast paths for desktop icons/wall + inner window content; evolve to full layer later". Both paths explored in Engineer work (compositor path always available, direct fast glass sampling for hot desktop bits).
Consensus: ship the massive visual upgrade in v3.282 using the hybrid approach, dense C, full backups, checklist, tests, arch+changelog updates. No API breakage for existing callers or X clients.

Decision adopted unanimously after Sentinel sign-off on guards.
