# Guardian Council — v3.147.0: interactive desktop — click a launched app to raise it

**Question:** v3.146 launched three coexisting apps but they were just pixels. Make the desktop USABLE: click a launched app window that's behind another and it raises to the front (z-order focus). Compose the multi-app launch + the WM's existing click-to-raise — without a kernel change.

## Architect
The WM already raises on click (efi_wm_click sets z=g_wz++ + composites, topmost-by-z hit-test). The new demonstration is composition: launch two OVERLAPPING app windows, then inject a click on the BACK window's exposed area and verify the overlap region flips to its colour. The apps themselves are passive (parked, infinite-yield); the kernel handles the raise. **Vote: overlapping launch + WM click-to-raise, zero kernel change.**

## Sentinel
Pure userspace → node/boot/claude safe (verify git clean). menuapp gains a 4th argv selector (an overlapping gold window) — selectors 1/2/3 are byte-unchanged so qdesktop stays green. The click must target the back window's EXPOSED area (not under the front window) so the hit-test routes to it. **Vote: yes; re-verify qdesktop + qlauncher after the menuapp change.**

## Scholar
Scheduling determines stacking: with two parked children, lx_run_one's round-robin runs the second-forked child (slot 1) FIRST, so the first-forked app (red) presents LAST and ends up on top. That's why the back window is the gold one — the test clicks gold's exposed corner (330,300) to raise it, then the overlap content point (268,272) flips red→gold. The before/after colour readback is the proof. **Vote: yes; the stacking order is deterministic and the readback is unambiguous.**

## Engineer
deskfocus.c (cow2): launch menuapp 1 (red@200,200) + menuapp 4 (gold@250,240, overlapping); yield 14x (both present); read the overlap (268,272) = red (app1 on top); AMNI_WM_CLICK at (330,300) (gold's exposed corner) → gold raises; read the overlap again = gold. ok = both launched + before red + after gold. Marker deskfocus-17 + a screendump of gold now overlapping red. **Vote: yes.**

## Pathfinder
Click-to-raise is the difference between "a picture of a desktop" and "a desktop". Stacked, clickable windows are exactly how a user juggles a browser, an editor, and a chat — bring the one you want to the front. The same routing already handles drag and taskbar-restore; this wires it to launched apps. **Vote: yes — the desktop is now usable, not just visual.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace interactive-desktop demo. Two overlapping launched apps; a click on the back window's exposed corner raises it to the front, verified by the overlap region flipping colour (red→gold) + a screenshot. No kernel change (menuapp gains a byte-additive 4th selector). Honest note: stacking order is set by the scheduler's deterministic round-robin (first-forked app presents last → on top), so the test clicks the back/gold window; the click→raise capability is the proven win.
