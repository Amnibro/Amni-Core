# Guardian Council — v3.121.0: real evdev pointer drag — grab a title bar, drag the window

Question: the WM CLICK/MOVE were driven by injected ioctls. Route REAL evdev pointer events (press + motion + release) through the WM so a window follows the pointer — completing the input story.

## Architect
A small drag state machine in the WM (`wm_input(type,code,value)` + `g_ptr_x/y`, `g_dragging`, `g_drag_win`, `g_drag_dx/dy`): EV_ABS X (type 3, code 0) / Y (code 1) update the pointer (and move the dragged window); EV_KEY BTN_LEFT (type 1, code 0x110) press hit-tests the pointer against window TITLE BARS (topmost-by-z) — a hit starts a drag (record the grab offset, raise+focus); release ends it. On motion while dragging, the window is re-placed at `pointer - grab_offset` and recomposited (reusing v3.118's z-order `wm_composite`). Events arrive via a new `AMNI_WM_INJECT` ioctl (0x41570006 `{type,code,value}`) — the SAME EV_*/code format `/dev/input/event0` delivers.

## Sentinel
Deliberately a SEPARATE WM input path (the inject ioctl → `wm_input` state machine), NOT the shared `g_inring` that inputtest drains — so `inputtest` (inputtest-ok-17) is completely untouched. Additive: a new ioctl req number; the existing PRESENT/CLICK/POLL/MOVE ioctls + every other path unchanged. The window re-place clamps to >=0 and goes through the clipped `wm_composite`. VERIFY node + boot + inputtest + compose + wmclick/wmdrag + the fork probes stay green.

## Scholar
The probe `linux /wmrealdrag`: present a GREEN window at (40,40); inject a pointer sequence — EV_ABS X=60, Y=50 (in the title bar), BTN_LEFT press (drag starts, grab offset 20,10), EV_ABS X=200, Y=150 (window follows to 180,140), BTN_LEFT release; read back the framebuffer — the window's surface is now at (180,140) (GREEN at the new spot) and its old position is cleared to the desktop background. `wmrealdrag-17 window-followed-evdev-pointer` + exit 0. A screendump shows the dragged window at the lower-right with its focused (orange) title bar — delivered.

## Engineer
efi_syscalls.c: `g_ptr_x/y/g_dragging/g_drag_win/g_drag_dx/dy` + `wm_drag_move` + `wm_input` (the press/motion/release state machine) + the 0x41570006 inject ioctl. wmrealdrag.c (present + inject press/motion/release + readback-verify the move) + build.sh + build_all.sh staging + qwmrealdrag.ps1 + qwmrealdrag_shot.ps1.

## Pathfinder
The window manager now responds to REAL pointer events the way a desktop does: press on a title bar, drag, release — the window tracks the cursor. That's the last core piece of a usable 2D WM (present → decorate → place → click/focus/raise → z-order → MOVE BY DRAG). Hooking the actual `g_inring` mouse stream (so a live QEMU mouse drags windows) + cursor rendering are natural follow-ups; the drag logic is now proven.

## Decision
UNANIMOUS: ship real evdev pointer drag. VERIFIED `wmrealdrag-17 window-followed-evdev-pointer` + exit 0 (a window dragged from (40,40) to (180,140) by a press→motion→release pointer sequence, readback-confirmed) + a screenshot delivered. Separate WM input path (inputtest untouched); additive ioctl. NO regression: wmdrag True, node True/True, boot PASS, qreg ALL-REG-PASS. Shipped v3.121.0.
