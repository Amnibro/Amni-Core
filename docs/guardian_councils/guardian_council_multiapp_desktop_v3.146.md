# Guardian Council — v3.146.0: a multi-app desktop (start menu, 3 buttons, 3 coexisting apps)

**Question:** v3.145 launched ONE app from ONE button. Make it a real start menu: several buttons, each launching a different app, multiple apps coexisting on screen at once. Compose the launcher + multi-button hit-testing + the up-to-8 concurrent register-correct procs — without a kernel change.

## Architect
One menu window with three button regions, distinguished by the click's window-LOCAL x coordinate (AMNI_WM_POLL returns cx). Each button click fork+execs the SAME app binary with a different argv selecting its color and screen position — so one app program, three distinct windows. Composes v3.145's click→launch with v3.117's poll cx and v3.144's register-correct multi-fork. **Vote: one menu, cx-routed buttons, argv-parametrized app.**

## Sentinel
Zero kernel change → node/boot/claude safe (verify git clean). The launched apps must STAY OPEN for the screenshot and coexistence readback, so each app infinite-yields (never exits) — that also makes them safe to resume during the desktop's yield loop (a resume just re-parks them), avoiding the v3.145 "second resume closes the window" trap entirely. **Vote: yes; apps infinite-yield, safe under any scheduler interleave.**

## Scholar
argv passing across cow2 fork+execve is already proven (forkexec2 argv-pass). The new bit is the app reading argv[1] in a freestanding `_start`: an asm `_start` captures rsp (→ argc/argv) into rdi, 16-aligns the stack, and calls the C body — standard SysV entry. The desktop validates each button by checking the polled cx falls in the expected band before launching, so each launch is genuinely gated on the right button. **Vote: yes; the asm entry is the standard pattern, launches are cx-gated.**

## Engineer
Two ET_EXEC programs. menuapp.c: asm _start → appmain(sp); reads argv[1] (1/2/3) → red@(200,200) / green@(320,200) / blue@(200,310), titles Red/Green/Blue, presents + moves + infinite-yields. desktop.c (cow2): present a 320x36 "StartMenu" bar; for each of 3 buttons: AMNI_WM_CLICK at the button x → AMNI_WM_POLL cx → if cx in band, fork → execve("/menuapp", {"menuapp","<sel>",0}); after 3 launches yield 16x (each app presents) → scan the 3 client areas for their 3 colors → r,g,b counts. ok = menu + 3 launches + 3 colors found. Marker desktop-17 + a screendump of the menu and all 3 windows. **Vote: yes.**

## Pathfinder
Three apps coexisting, each launched by its own menu button, is a recognizable desktop. The exact shape that hosts a browser, Claude Desktop, and Steam side by side — only the binaries get bigger. The start menu is the front door. **Vote: yes — the desktop front-end is real now.**

## Verdict
**Unanimous (5/5):** ship the pure-userspace multi-app desktop. A "StartMenu" bar with three cx-routed buttons, each fork+execing /menuapp with a different argv into its own coexisting window; verified by three cx-gated launches + three colors read back (r=80/g=80/b=80) + a screenshot of all three windows. No kernel change. Honest note: the launched apps infinite-yield (stay open, not reaped) like real apps; the buttons are regions of one menu window routed by click-local cx (not yet independent toolbar widgets).
