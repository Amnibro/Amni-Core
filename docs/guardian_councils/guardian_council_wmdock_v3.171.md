# Guardian Council — v3.171.0: a bottom taskbar/dock showing all open windows (GUI pivot)

Question: the node-fork mechanism is proven + its last step documented for a careful effort. PIVOT to a fresh GUI/multiprocess north-star advance — what is the biggest real, safe, visible move?

## Architect
The desktop has windows + start menu + launcher + a minimized-window taskbar (top-left, what wmtask checks), but no real DOCK showing ALL running windows — the quintessential multi-process desktop element. Add a bottom dock strip with a cell per open window (its title), the focused one highlighted. It makes the multi-process desktop tangible (you see every app) and directly advances the maintainer's "pretty UI". Vote: bottom dock.

## Sentinel
wmtask (wmtask-17) reads barwhite() over y=8..30, x=8..96 — the TOP-LEFT, where the existing wm_taskbar draws minimized cells. DO NOT touch wm_taskbar or that region, or wmtask breaks. So ADD a NEW wm_dock at the BOTTOM (y=H-28), leaving wm_taskbar untouched. The dock is additive visual rendering in the two existing blit paths (wm_composite front + amni_wm_blit back) — no new render-loop edit, no behavioral change beyond drawing the strip, no-op when no windows. Other WM probes read window pixels near the top (cascade y<360), far from the bottom dock. Vote: YES, add a separate bottom dock, wm_taskbar byte-unchanged.

## Scholar
Verify host-side without relying only on a screenshot: present 3 titled windows; sample the desktop background at a known empty pixel (2,2); count bottom-dock-row pixels (y=H-14) that differ from bg — the full-width dock bar yields a large count (≈ screen width). Assert barpx >= 200 + all 3 windows presented. A screenshot then visually confirms the cells + titles + the focused highlight. Vote: barpx readback + screenshot.

## Engineer
wm_dock(fb,stride,W,H): a 28px bottom strip (bar color + top edge highlight) + a cell per used window (focused=orange, minimized=dim, normal=gray) with its title via kgo_text. Called after wm_taskbar in wm_composite + amni_wm_blit. wmdock.c presents 3 windows (Term/Files/Editor), counts barpx, parks (windows auto-close on exit). New prog only; no new ioctl. Vote: one function + two call sites + one prog.

## Pathfinder
This is a real, visible desktop capability — the multi-process desktop now shows its running apps in a dock, the kind of UI a browser/Claude-Desktop/Steam session needs. It is a clean pivot off the (completed) fork frontier onto the GUI dimension of the north star. Vote: ship it, name it wmdock-17, deliver a screenshot.

## Verdict — UNANIMOUS
Ship `wm_dock` (marker `wmdock-17`): a bottom taskbar/dock strip drawn by the compositor (wm_composite + amni_wm_blit) showing a titled cell per open window, the focused one highlighted; wmdock.c presents 3 titled windows and verifies the dock bar (barpx readback) + a screenshot confirms the cells. wm_taskbar (the top minimized-window bar wmtask depends on) is NOT touched; additive visual rendering only; no-op when no windows. Re-verify wmtask + all wm/desktop probes. Revert to backup on any break.
