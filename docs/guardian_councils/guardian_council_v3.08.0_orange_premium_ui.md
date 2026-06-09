# Guardian Council — v3.08.0 Amni-orange premium UI refresh

**Task (Pillar 3, UI/UX):** make the default desktop look premium — depth, warmth, orange glow — not the cold-blue / garish-waves default. Changes: (1) default theme accent → Amni orange + warm-dark chrome, (2) a premium dark-gradient wallpaper with an orange radial glow as the new default (waves preserved via `background waves`/`amni` selectable), (3) a depth bevel + separator on window title bars.

## Architect
All changes ride existing primitives (gTH_* theme vars, render_bg gradient+glow, gfx_fill). No new layout, no moved elements → no hit-test changes → bootability + click map untouched. The wallpaper default moves to a dedicated mode 11 (render_bg premium) so mode 0 waves stays reachable. **Approve.**

## Sentinel
Pure color/value + 2 thin fill lines. boot_smoke MUST stay green; verify the actual PNG shows the orange/premium look (a real visual diff, not just a code change). No element moved, so no injected-click test needed. **Approve.**

## Scholar
the maintainer's brief: depth/elevation, gradients, orange GLOW, refined spacing — NOT flat recolors. This delivers a gradient wallpaper + radial glow (depth), an orange accent that propagates to start button/focus/icons/taskbar line (warmth), and a title bevel+separator (elevation). The orange is warm (255,140,40), the glow amber and subtle (radial, max ~30% blend) — premium, not neon. **Approve.**

## Engineer
gTH_* changed in BOTH the init globals (lines 19-24) and gfx_set_theme id==0 (line 34) so it's orange whether or not set_theme runs. gWallpaperMode default 0→11; render_bg else handles 11 → premium. `amni`/`premium`/`aurora` added to the background command. Kernel recompiles; suite must stay 5399/0. **Approve.**

## Pathfinder
A premium first-boot look matters for the USB-boot demo and the whole "daily-driver-aspiring OS" goal. Orange = the Amni identity. This is the first concrete step of the UI/UX pillar; more (glass taskbar, start-menu polish, animated focus) can follow. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: orange theme + premium orange-glow wallpaper (default mode 11) + title bevel/separator; verify via qshot before/after PNG; boot_smoke green.
