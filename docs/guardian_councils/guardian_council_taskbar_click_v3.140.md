# Guardian Council — v3.140.0: click a taskbar button to restore

Question: v3.139's taskbar shows minimized windows but you can't act on it. Make a click on a taskbar button restore that window — a real taskbar interaction.

## Architect
efi_wm_click already hit-tests windows topmost-by-z. Add a taskbar hit-test FIRST: if the click lands in the taskbar row (y 8..30) within a button's 88px width, compute button index n = (sx-8)/92, find the n-th minimized window (same iteration order wm_taskbar draws), and restore it (hidden=0, raise z, focus). Also exclude hidden windows from the normal window hit-test so a click can't land on something off-screen. Vote: taskbar hit-test at the start of efi_wm_click.

## Sentinel
The taskbar hit-test only triggers for clicks in y 8..30 (the taskbar band, above the cascaded windows at y 40+), so window clicks (wmclick/wmdrag inject at window coords, y 40+) still route to the normal hit-test. Adding !hidden to the normal hit-test only changes behavior for hidden windows (which weren't validly clickable anyway). Re-verify wmclick/wmdrag/wmtask/wmmin/wmclose. Back up efi_syscalls.c (committed v3.139). Vote: SAFE if click/drag/taskbar probes stay green (they did).

## Scholar
Verify the full minimize -> click -> restore cycle by pixels. Present a blue window, title "App1", read its surface (blue). Minimize it -> read the surface region (no longer blue -- gone). AMNI_WM_CLICK at the button's coords (20,18) -> read the surface region (blue again -- restored). Assert vis==blue && after-min!=blue && after-click==blue. The screenshot shows the restored "App1" window. Vote: 3-point pixel cycle.

## Engineer
efi_wm_click: if (sy in 8..30 && sx>=8 && (sx-8)%92<88) { n=(sx-8)/92; find n-th used&&hidden window; unhide + raise + focus + wm_composite; return } else normal hit-test (now skips hidden). wmclickr.c: present blue window, title, minimize, AMNI_WM_CLICK(20,18,1), assert the surface cycles blue->notblue->blue -> wmclickr-17. Vote: ship.

## Pathfinder
This turns the taskbar from a passive label into a working control: hide a window to the bar, click it to bring it back -- the core windowing loop every desktop has. With present/move/close/resize/title/minimize + a clickable taskbar, Amni-Core has a usable window manager. Next: a clock/tray in the taskbar, a start menu, or right-click context. Vote: ship; the taskbar is now interactive.

## Verdict
UNANIMOUS: extend efi_wm_click with a taskbar-button hit-test (button n -> restore the n-th minimized window) + exclude hidden windows from the normal hit-test. Verify wmclickr-17 (minimize then click-restore, 3-point pixel readback) + a screenshot + NO regression across wmclick/wmdrag/wmtask/wmmin + all WM/console + boot/node/fork/TLS/claude + qreg + suite.
