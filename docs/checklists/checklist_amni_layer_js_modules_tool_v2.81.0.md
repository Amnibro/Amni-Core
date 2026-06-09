# Checklist — Amni-Layer/Linux: multi-file JS modules + a JS tool (QuickJS) v2.81.0

- [x] Guardian council (brief) + backups (build_all.sh *.v2.81.0.bak)
- [x] programs/mathmod.js (export add17/PRIME/isPrime) + programs/jsmain.js (import { ... } from
      "./mathmod.js")
- [x] VERIFY LIVE (MILESTONE B): `linux qjs -m jsmain.js` -> qjs ES module loader resolved+loaded
      ./mathmod.js from the OS FS; add17(136)=153, PRIME=17, isPrime(17)=true, module import WORKS,
      exit 0 (build/jsmain.png) -- a real JS module system on Amni-Core
- [x] programs/jstool.js: import std; read hello.txt, count lines/words, uppercase, write jstool.out,
      read it back (fixed a fixture-only shell-escaping bug by writing the file with proper \n escapes)
- [x] VERIFY LIVE (A): `linux qjs -m jstool.js` -> read hello.txt (257 bytes, 5 lines, 43 words),
      wrote+reread jstool.out (319 bytes), read->transform->write OK, exit 0 (build/jstool.png)
- [x] NO kernel change -- qjs module loader + std use existing openat/read/write/fstat; BOOTX64.EFI
      byte-identical -> suite 5399/0 + test_linuxabi 40/40 carry over; boot_smoke PASS
- [x] build_all.sh stages mathmod.js + jsmain.js + jstool.js
- [x] changelog + architecture-map; engineering build v2.81.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (mathmod.js + jsmain.js + jstool.js)
- [ ] NEXT: a multi-module JS app (2-3 modules) OR JSON config-driven JS tool; toward a real JS
      application on Amni-Core -> Node-class -> Claude Code
