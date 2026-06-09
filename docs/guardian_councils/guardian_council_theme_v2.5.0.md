# Guardian Council — Theme system + backgrounds (v2.5.0)

**Goal:** the maintainer wants a SERIOUS UI repolish: a Windows 11 look with a switchable NixOS/Hyprland-rice option, plus changeable backgrounds. The desktop currently hardcodes all colors and renders a debug overlay on screen.

## Proposals
- **Architect:** Don't rewrite the renderer — introduce runtime theme variables in gfx.c (`gTH_accent`, taskbar/title/body colors) and a `gfx_set_theme(id)` that loads a preset. Route the existing taskbar/window draws through them. Minimal, reversible, no layout churn.
- **Pathfinder:** Three presets cover the ask: Amni (current), Windows 11 (blue bloom + slate chrome + Win11 blue), NixOS (catppuccin base + mauve accent). Backgrounds = a `render_bg` with gradient + radial bloom, mode-selected.
- **Sentinel:** DO NOT touch the taskbar/window click hit-tests — the mouse just started working and centered-taskbar/rounded-corners would move hit regions. Defer those to a dedicated iteration with hit-test updates. Recolor only this round.
- **Engineer:** Watch the render order: `gfx_desktop` blits a persistent wallpaper texture over the backbuffer, which would wipe a procedural background. Add a `gTH_custombg` flag so it skips the blit when render_bg owns the frame. Keep the bloom cheap (bounded radial, not full-screen per-pixel trig).
- **Scholar:** The on-screen debug overlay (`m=`/`ah=`…) must be gated (default off, F12). A clean default desktop is half the "repolish".

## Verdict — UNANIMOUS
Runtime theme variables + `gfx_set_theme` presets (Amni/Win11/NixOS); `render_bg` with 5 background modes; `gTH_custombg` to fix the wallpaper-blit overwrite; gate the debug overlay (F12); expose via `theme`/`background` shell commands + the Settings app switcher. **Recolor only — no taskbar/window hit-test changes this round** (protect the working mouse). Verify visually with QMP screendump.
