# Checklist — Amni-Layer/Linux: a REAL static-musl libc binary runs (MILESTONE) v2.57.0

- [x] zig install completed (scoop, zig 0.16.0) -> zig cc -target x86_64-linux-musl available
- [x] Build programs/hellomusl.c (real libc printf/puts/argv) as static-PIE musl:
      `zig cc -target x86_64-linux-musl -fPIE -pie -O2` -> ET_DYN (e_type 03), no PT_INTERP, ~1.3MB
      (note: zig's -static-pie produced ET_EXEC which our AllocateAnyPages loader can't place; -fPIE -pie
       gives the ET_DYN static-PIE the loader relocates)
- [x] programs/build.sh: reproducible hellomusl build via zig (guarded by zig presence)
- [x] scripts/build_all.sh: stage hellomusl
- [x] CREED FIX: boot splash version macros VER_MIN/VER_PAT were 6/6 (v0.6.6!) -> 17/0 (v0.17.0);
      serial now shows "Amni-Core GPU OS v0.17.0" matching the rest
- [x] NO new kernel syscalls needed -- the v2.54/v2.55 libc-readiness (auxv + arch_prctl/writev/
      fstat/brk/set_tid_address/etc) was already complete; musl crt0 Just Worked
- [x] build_all OK (BOOTX64.EFI 565248 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (MILESTONE): `linux hellomusl` in the normal desktop OS printed via REAL libc:
      "hello from a REAL static-musl libc binary on Amni-Core / argc=1 argv0=linux /
       sum 1..17 = 153 / puts works too -- libc stdio is LIVE" + clean exit 0 (build/hellomusl.png)
- [x] changelog + architecture-map; engineering build v2.57.0 (skip 2.56; on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + all linux fixtures + hellomusl)
- [x] memory: note real static-musl libc runs + zig toolchain
- [ ] NEXT: a richer libc binary (file I/O / args / math) -> then a multi-call program -> toward Node
