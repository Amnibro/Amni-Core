# Guardian Council — v3.145.0: a start-menu / app launcher (click → launch → window)

**Question:** The multi-process substrate is strong (up to 8 isolated concurrent windowed procs, register-correct fork, reaper, full WM). Make it FEEL like a desktop: a button you click that launches a real separate program whose window appears. Compose WM-click-detection + fork + execve + window present — without a kernel change.

## Architect
This is a composition iteration, not new kernel surface. A "launcher" program presents a button window; an injected click routes to it (existing AMNI_WM_CLICK + POLL); on a detected click the launcher fork+execs a real separate binary ("/appwin") that presents its own window. Everything needed already exists (v3.114 fork+exec, v3.116 present, v3.117 click/poll, v3.144 register-correct fork). **Vote: pure-userspace launcher + appwin, zero kernel risk.**

## Sentinel
Zero kernel change = node/boot/claude cannot regress; verify by `git status src/kernel` clean. The one subtlety: v3.125 auto-closes a child's windows on exit, so the launched app must present-then-PARK (sched_yield) rather than exit immediately, and the launcher must read the app's window back during the parked window (one yield), before any resume re-runs the app to exit. **Vote: yes; appwin yields after presenting, launcher reads after exactly one yield.**

## Scholar
The click→launch wiring is the real new capability. The launcher injects AMNI_WM_CLICK at its own button, polls (focused==1) to confirm the button "press", and only then forks+execs — so the launch is genuinely gated on the click. The proof is layered: focused==1 (click detected) + the exec'd program ran (serial-confirmed during bring-up) + the app's window pixels read back green (gc counts green pixels in the app's client area). **Vote: yes; the launch is click-gated and pixel-verified.**

## Engineer
Two small ET_EXEC programs. appwin.c: present a 100x60 green surface, title "App", move to (200,200), sched_yield (stays open, not auto-closed). launcher.c (cow2): present a 120x44 blue "LaunchApp" button, AMNI_WM_CLICK on it, AMNI_WM_POLL → focused; if focused, fork → child execve("/appwin"); parent yields once (appwin presents+parks), scans the app's client area for green → gc; ok = button presented + click detected + launched + gc>=20. Marker launcher-17 + a screendump of button + green app window. **Vote: yes.**

## Pathfinder
This is the visible turning point: Amni-Core stops being "a kernel that can fork" and becomes "a desktop where you click to launch apps." The exact same path scales to launching a browser or Claude Desktop from a menu — the launcher just execs a bigger binary. The app staying open (parked) after launch is realistic (apps don't exit instantly). **Vote: yes — this is the desktop taking shape.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace app launcher. A launcher button whose click fork+execs a real separate program (/appwin) that presents its own window; verified by click-detection (focused==1) + the app's green window read back (gc=558) + a screenshot of both. No kernel change. Honest note: the launched app parks (stays open) rather than being reaped — it's left running like a real app; the click→launch→window path is the proven capability.
