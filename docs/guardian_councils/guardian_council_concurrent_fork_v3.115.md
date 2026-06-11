# Guardian Council — v3.115.0: two concurrent processes both draw to /dev/fb0 — the multi-process GUI model, on screen

Question: the concurrent-fork machinery (v3.112-114) is proven. Can it produce a REAL multi-process GUI scenario — two processes both drawing to the framebuffer concurrently, the literal shape of a desktop?

## Architect
Everything needed already exists: concurrent fork (v3.112-114), the `/dev/fb0` device (FK_FB + ioctl FBIOGET_FSCREENINFO/VSCREENINFO + fd-backed mmap → the GOP framebuffer phys), and the framebuffer phys is identity-mapped under the child's fk_cr3 (cow_build2 maps the first 16 GB identity outside the 2 windows). So a forked child can open+mmap+draw to `/dev/fb0` in its own address space, and the parent draws too — both hit the SAME shared framebuffer (correct: a desktop has many processes drawing to one screen). ZERO kernel change — this is an end-to-end capability proof on the existing primitives.

## Sentinel
The framebuffer is a shared device; both processes drawing to disjoint regions is exactly right. The fd table is global kernel state, so the child and parent each get their own fd (no isolation needed — both just mmap the same fb phys). Because no kernel/core code changed (only a new test program + its build recipe + probe), the regression surface is nil; still verify boot + node + fbtest + the fork probes + qreg.

## Scholar
The probe `linux cow2:/forkcow3fb`: parent forks; the CHILD opens/dev/fb0, mmaps, draws a RED rect at (30,30) 80x60, exits status 7; the PARENT draws a GREEN rect at (130,30) 80x60, then wait4-reaps the child and reads back BOTH pixels — RED at (50,50) [the child's draw] AND GREEN at (50,150) [its own]. `forkcow3fb-17 two-procs-drew-concurrent` + exit 0. The parent reading the CHILD's red pixel is the proof: the child's draw landed in the shared framebuffer while running isolated. A QEMU `screendump` (monitor screendump → PPM → PNG) captured the two rects on screen — delivered to the maintainer.

## Engineer
forkcow3fb.c (fbsetup = open/ioctl×2/mmap like fbtest; fill = rect blit; parent reads back both pixels) + build.sh recipe + build_all.sh staging + qforkcow3fb.ps1 (serial marker) + qforkcow3fb_shot.ps1 (adds a QEMU `-monitor` socket → `screendump` → PPM, converted to PNG). No kernel files touched.

## Pathfinder
This is the multi-process GUI model made visible: two processes, two isolated address spaces, both producing pixels on one screen. That's a compositor + apps, a browser's process-per-tab, a desktop session — the exact shape of browser/Electron/Steam. The concurrent-fork foundation (v3.112-115: fork → multi-child → fork+exec → concurrent GUI draw) is complete enough to carry a real windowed multi-process app. Next: a forked/exec'd child that draws through the COMPOSITOR (window management), or N>2 via dynamic page tables, or the node child_process bridge for Electron.

## Decision
UNANIMOUS: ship the two-process framebuffer draw. VERIFIED `forkcow3fb-17 two-procs-drew-concurrent` + exit 0 (the parent read back both the child's RED and its own GREEN from the shared fb) + a screenshot delivered. ZERO kernel change — a clean end-to-end capability proof on the existing primitives. NO regression (no core code touched; qreg ALL-REG-PASS). Shipped v3.115.0.
