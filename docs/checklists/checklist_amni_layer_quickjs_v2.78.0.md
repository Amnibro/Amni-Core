# Checklist — Amni-Layer/Linux: REAL JavaScript via QuickJS (MILESTONE) v2.78.0

- [x] Guardian council + backups (*.v2.78.0.bak)
- [x] Fetched QuickJS 2024-01-13 (curl, bellard.org, 765KB xz) + extracted (7z) -> build/qjs_src
- [x] Built qjs static-PIE musl with zig cc (quickjs/libregexp/libunicode/cutils/quickjs-libc/libbf/qjs
      + repl_stub.c for the qjsc_repl bytecode we don't run); ET_DYN, ~6.8MB; scripts/build_qjs.sh
      (reproducible: fetch+extract+build)
- [x] FIRST RUN: qjs loaded + JS engine initialized fully, but `hello.js: I/O error` -> blocker found:
      musl stdio fread reads file data via readv(19) which we lacked (had writev only)
- [x] linuxabi.c: added readv(19) (scatter sys_read across iovecs, stop on short/EOF) -- symmetric to
      writev(20)
- [x] test_linuxabi.c: readv scatters across iovecs -- now 40/40
- [x] programs/hello.js (print + loop + closure prime test + Math.sqrt); build_all.sh stages qjs+hello.js
- [x] build_all OK (BOOTX64.EFI 575488 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (HUGE MILESTONE): `linux qjs hello.js` -> "Rao! Real JavaScript running on Amni-Core
      via QuickJS / sum 1..17 = 153 / 17 is prime: true / JS Math.sqrt(289) = 17", exit 0 (build/qjs.png)
- [x] changelog + architecture-map + memory; engineering build v2.78.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + qjs + hello.js)
- [ ] NEXT: a bigger JS script (arrays/JSON/regex/closures) -> qjs REPL via stdin -> toward a JS
      runtime with the event loop wired (toward Node-class) -> Claude Code
