# Guardian Council — v3.10.0 Elevated window focus + chrome polish

**Task (Pillar 3, UI/UX):** premium window chrome in `gfx_win_draw` — (1) a subtle gradient sheen on the title bar (depth), (2) an elevated double focus ring (brighter orange inner + soft outer glow), (3) hover glow on the min/max/close titlebar buttons.

## Architect
All changes are inside `gfx_win_draw`, pure paint. The gradient sheen overlays the flat title fill (between the rounded corners, drawn before the accent strip so the orange top stays). The focus ring becomes two concentric outlines. Buttons keep their exact positions. **Approve.**

## Sentinel
No clickable element moves — button rects (cbx/mbx/nbx, bw, bh) are unchanged, so the existing close/min/max hit-tests in efi_main.c still match exactly; no hit-test edit needed. Verify the focused window shows the brighter ring + gradient in the PNG; the buttons' hit-tests are untouched so they remain functional. **Approve.**

## Scholar
Hover detection reads `c->mx/c->my` against each button rect (same rects used to draw) → highlight only. Close hover → brighter red; min/max hover → orange-tinted. The focus ring uses gfx_rect_round outlines at R+1 (bright, blend 120) and R+2 (soft, blend 45) — concentric, non-overlapping pixels. **Approve.**

## Engineer
gfx_grad_v(c,x,y,w,h,top,bot) is the existing taskbar gradient primitive. Pure gfx; suite stays 5399/0. boot_smoke must stay green. **Approve.**

## Pathfinder
Elevated focus + a sheened title + responsive buttons make windows feel tactile and premium — the daily-driver polish. Builds toward richer app chrome. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: title gradient sheen + double orange focus ring + button hover glow; verify focused-window PNG (visible ring+gradient); no hit-test change (buttons not moved); boot_smoke green.
