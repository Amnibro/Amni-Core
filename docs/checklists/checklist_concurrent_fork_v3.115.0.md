# Checklist — v3.115.0: two concurrent processes both draw to /dev/fb0 (multi-process GUI model, on screen)

- [x] Scan: concurrent-fork machinery (v3.112-114) + the /dev/fb0 draw pattern (fbtest.c: open/ioctl FBIOGET_FSCREENINFO 0x4602 + VSCREENINFO 0x4600/mmap/blit)
- [x] Realize: framebuffer phys is identity-mapped under the child's fk_cr3 -> a forked child can draw to /dev/fb0; ZERO kernel change needed (capability proof on existing primitives)
- [x] Guardian council (docs/guardian_councils/guardian_council_concurrent_fork_v3.115.md)
- [x] forkcow3fb.c (parent forks; CHILD draws RED rect at 30,30 + exit 7; PARENT draws GREEN rect at 130,30 + wait4 + reads back BOTH pixels) + build.sh recipe + build_all.sh staging
- [x] qforkcow3fb.ps1 (serial marker, port 55645) + qforkcow3fb_shot.ps1 (QEMU -monitor screendump -> PPM, port 55646/55647)
- [x] Build clean; forkcow3fb staged
- [x] VERIFIED `linux cow2:/forkcow3fb`: forkcow3fb-17 two-procs-drew-concurrent + exit 0 (parent read back the CHILD's RED pixel @50,50 AND its own GREEN @50,150 from the shared fb -> both processes drew concurrently)
- [x] SCREENSHOT captured (screendump -> forkcow3fb.ppm 8.3MB -> PNG via PIL) + delivered to the maintainer (RED child rect + GREEN parent rect on screen)
- [x] NO kernel/core change -> regression surface nil (only a new test program + build recipe + probes)
- [x] full qreg ALL-REG-PASS (clean run, serial 19664B)
- [x] CHANGELOG + node_plan + arch-map updated
- [x] VERSION bump 3.114.0 -> 3.115.0
- [x] commit (NO coauthor trailer) + push origin/master (build/*.ppm + *.png gitignored, not committed)
