# Checklist: cheaper render + glassy window chrome (v3.200.0) — DONE

- [x] Backup efi_syscalls.c -> backups/efi_syscalls.c.v3.200.bak
- [x] Add g_wm_dirty flag + wm_blend/wm_lerp/wm_round_skip helpers
- [x] efi_wm_text: per-primitive wm_composite() -> g_wm_dirty=1
- [x] wm_render: per-primitive wm_composite() -> g_wm_dirty=1
- [x] efi_wm_fill: per-primitive wm_composite() -> g_wm_dirty=1
- [x] xsrv_pump_fd composites ONCE per drained batch (the cheap flush; also fixes foreground-app fb update since desktop loop is paused)
- [x] Unify wm_draw_one to delegate to wm_draw_one_to (killed duplicate body)
- [x] wm_draw_one_to: gradient titlebar + top sheen + rounded corners + drop shadow + focus glow border
- [x] Build OK (814080 bytes)
- [x] boot_smoke PASS
- [x] Real xeyes screenshot: eyes draw + glassy chrome visible (build/xeyes_glass_fixed.png)
- [x] changelog updated
- [ ] memory + commit/push

## Diagnostic note (node-arc method)
xeyes X stream: C id=10 par=619(root) 150x100 (shell); C id=11 par=10 (eyes widget); M id=10 wmid=0 (only shell mapped); A id=11 wm=0 ox=0 oy=0 na=2 fg=white (two scleras drawn into shell surface 0 at offset 0,0 via xs_resolve nesting). Unhandled-but-harmless in stream: op18 ChangeProperty x11, op72 PutImage x2, op53/54 CreatePixmap/FreePixmap (swallowed).

## Next rung: xcalc (real Athena toolkit app)
Vendor libXaw7 + libXpm4. Add X opcodes: QueryFont(47)+QueryTextExtents(48)+OpenFont(45) [font metrics = THE blocker for any toolkit], PolyText8(74), PolyLine(65), PolySegment(66). Fix CreatePixmap(53) collision (split from 53||54 no-op group). Maybe select(23)/pselect6(270) if libXt uses them.
