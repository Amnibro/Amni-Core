# Checklist — Amni-Layer/Linux: envp + time + combined tool + Node probe v2.70.0

- [x] Guardian council (guardian_council_amni_layer_linux_env_tool.md) + backups (*.v2.70.0.bak)
- [x] linuxabi.c: build_stack += envc/envp (layout argc/argv/NULL/envp/NULL/auxv); amni_linux_run
      builds a static env (PATH/HOME/TERM/USER/PWD/SHELL) + recomputes 16-aligned stack size
- [x] linuxabi.c dispatch: gettimeofday(96)->fill timeval from TSC, time(201)->seconds (+fill arg)
- [x] linuxabi.h: build_stack signature (envc/envp)
- [x] test_linuxabi.c: gettimeofday fill, time returns seconds, build_stack threads envp -- now 29/29
- [x] host-verify test_linuxabi (29/29)
- [x] programs/musltool.c: getenv(USER/TERM/PATH) + gettimeofday + open/read + uppercase transform +
      open(O_CREAT)/write + read-back ; build.sh + build_all.sh build/stage via zig
- [x] build_all OK (BOOTX64.EFI 568320 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (MILESTONE): `linux musltool hello.txt out.txt` -> USER=root TERM=amni
      PATH=/EFI/amni/programs, gettimeofday t=66, read hello.txt (4 lines/257B), UPPERCASED, wrote
      out.txt (327B), read back, CHAINED OK, exit 0 (build/musltool.png)
- [x] NODE PROBE: programs/muslthread.c (pthread_create) -> rc=11 (EAGAIN), degraded cleanly (no crash),
      exit 0 -> threads need real clone(56)+futex wait/wake = the next Node rung (documented)
- [x] changelog + architecture-map; engineering build v2.70.0 (skip all 2.6x; on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all fixtures + musltool + muslthread)
- [ ] NEXT: real clone(56) (single-address-space thread on a new stack) + futex wait/wake semantics ->
      pthread works -> the big rung toward Node's libuv thread pool
