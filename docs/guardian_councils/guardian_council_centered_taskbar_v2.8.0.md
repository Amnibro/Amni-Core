# Guardian Council — Win11 centered taskbar (v2.8.0)

**Goal:** Give the Windows 11 theme its signature centered taskbar + centered start menu, without regressing the freshly-working USB boot-mouse clicks.

## Proposals
- **Architect:** Centering moves the start button and window buttons, so the renderer and the click hit-tests MUST agree on positions. Compute the layout once in `gfx_taskbar` and stash it in shared globals; have `hit_start` and the window-button hit read those. Single source of truth.
- **Sentinel:** Order matters — render runs at loop-end (~efi_main:6040), clicks earlier. A 16 ms lag between "layout computed" and "layout used" is invisible, and the initial `frame()` seeds the globals before the first click. Acceptable. Per-theme `gTH_center` so only Win11 centers.
- **Engineer:** Start menu must follow the centered button (open above it, clamped on-screen) and its hit-test must use the same centering formula. Duplicate the formula in render + hit-test, both reading `gTB_startX`.
- **Pathfinder:** Don't just trust the math — inject a real click at the new coordinates over QMP (USB boot-mouse path) and confirm the menu opens. Pixels lie; a landed click doesn't.

## Verdict — UNANIMOUS
Shared layout globals set by `gfx_taskbar`, read by both hit-tests. `gTH_center` per theme. Centered start menu + matching hit-test. Verify with an injected click screenshot, not just a render.
