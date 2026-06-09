# Checklist — Amni-Layer/Linux: writev/fstat/nanosleep + musl-toolchain fetch v2.55.0

- [x] Guardian council (guardian_council_amni_layer_linux_musl.md) + backups (*.v2.55.0.bak)
- [x] linuxabi.c dispatch: writev (20) gathers iovecs -> sys_write returns total; fstat (5) zeros
      stat + st_mode=S_IFCHR (line-buffered stdout); nanosleep (35) -> 0
- [x] programs/linuxhellomusl: programs/hellomusl.c written (real libc printf/puts/argv) -- pending zig
- [x] programs/linuxwritev.c: -nostdlib fixture exercises writev (3 iovecs) + fstat(1) + nanosleep,
      verifies + prints ALL OK
- [x] programs/build.sh + scripts/build_all.sh: build + stage linuxwritev (+ hellomusl when present)
- [x] test_linuxabi.c: writev gather, fstat mode, nanosleep -- now 18/18
- [x] host-verify test_linuxabi (18/18)
- [x] build_all OK (BOOTX64.EFI 565248 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE: `linux linuxwritev` -> writev gathers 3 iovecs into 1 write + writev+fstat+nanosleep
      ALL OK, clean exit (build/linuxwritev.png)
- [x] changelog + architecture-map; engineering build v2.55.0 (on-screen OS stays v0.17.0)
- [x] refresh USB D: (BOOTX64 + linux fixtures + linuxwritev)
- [~] zig (static-musl cc) downloading in background (scoop, ~74MB/~85MB at finalize) -- NOT yet done
- [ ] NEXT: when zig lands -> build real static-musl `hellomusl` -> run `linux hellomusl` ->
      report how far real libc gets (likely needs writev[have]/set_robust_list[have]/rseq[->-38]);
      that's the milestone, then onward to Node
