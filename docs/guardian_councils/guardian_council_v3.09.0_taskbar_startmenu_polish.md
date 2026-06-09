# Guardian Council — v3.09.0 Taskbar glass glow + branded Start menu

**Task (Pillar 3, UI/UX):** (1) a glass orange-glow lit edge on the taskbar; (2) a branded "Amni-Core" accent header on the Start menu; (3) brighter orange hover + a left accent bar on menu items.

## Architect
Taskbar glow = 5 blended rows under the existing accent line (pure paint, no layout). Start header = grow the menu by a new `GFX_START_HDR` define, draw an accent strip + label, push items down by HDR. The header height lives in one #define used by BOTH the render (gfx.c) and the hit-test (efi_main.c). **Approve.**

## Sentinel
Moving the menu items is the only risk. The hit-test (`efi_main.c` mh + iy) MUST add `GFX_START_HDR` exactly as the render does — verified by an injected click on a menu ITEM landing on the right app (not just the start button). Do that 2-click test. **Approve, demand the item-click verification.**

## Scholar
Both render and hit-test compute `mh=n*ITEM_H+10+HDR` and `iy=base+5+HDR+i*ITEM_H` from the same `GFX_START_HDR` — algebraically identical, so they stay in sync. The menu is bottom-anchored (`my=h-TASKBAR-mh-4`), so growing mh shifts the whole menu up uniformly; items stay aligned. **Approve.**

## Engineer
Pure gfx + one define + the mirrored hit-test. Suite stays 5399/0 (no host logic touched). boot_smoke must stay green. Orange glow uses gfx_blend (existing). **Approve.**

## Pathfinder
A branded Start header ("Amni-Core") + a glowing glass taskbar reads as a real premium OS, not a toy — exactly the polish the maintainer asked for (depth, glow, refined spacing). Sets up further app-window chrome polish. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: taskbar glow edge + Start `GFX_START_HDR` header (render + hit-test in lockstep) + brighter hover/left bar; verify via before/after screenshot AND a 2-click test (open menu → click an item → app opens = hit-test landed); boot_smoke green.
