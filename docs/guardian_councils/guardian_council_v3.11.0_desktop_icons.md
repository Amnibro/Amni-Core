# Guardian Council — v3.11.0 Desktop icon polish (+ UI-saturation assessment)

**Task (Pillar 3, UI/UX):** polish the desktop icons in `gfx_desktop` — label drop-shadow for legibility over the bright wallpaper, a 2-layer elevated orange hover glow, a crisper tile border. No icon moved. Then honestly assess UI saturation and propose the next direction.

## Architect
All edits are paint inside the per-icon loop; icon positions (`c->icon_x/icon_y[]`) are unchanged, so the hit-test (which reads the same arrays) still matches — no hit-test edit. **Approve.**

## Sentinel
Label legibility is the real win (light text over a bright orange-glow wallpaper was low-contrast). A dark shadow at +1,+1 then brighter text fixes it. Verify the labels read cleanly in the PNG; boot_smoke green. **Approve.**

## Scholar
Hover glow = two concentric rounded fills (soft outer blend 38 + bright inner blend 82) behind the icon — only when `hover_icon==i`. Hovered label goes full white. Tile border brightened (accent→white 55). All cohesive with the orange theme. **Approve.**

## Engineer
Pure gfx_desktop changes; suite stays 5399/0. No new defines, no layout move. **Approve.**

## Pathfinder
This is the 4th UI iteration — the dramatic wins (orange theme, branded header) are banked; returns are now incremental. After this, the higher-value move is a GUI "Claude chat" app window (UI + the coding pillar combined, key-ready) or the Node arc. Propose to the maintainer; default to the Claude GUI app. **Approve.**

## Verdict
**5/5 APPROVE.** Ship the icon polish (label shadow + hover glow + border), verify the static PNG shows sharper labels, keep boot_smoke green; then propose the GUI Claude chat app as the next direction.
