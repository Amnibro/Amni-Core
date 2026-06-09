# Checklist — Amni-Layer/Linux: robust JS + async event loop (QuickJS) v2.79.0

- [x] Guardian council (brief) + backups (build_all.sh *.v2.79.0.bak)
- [x] programs/jstest.js: arrays (sort/map/filter/reduce), JSON.stringify/parse round-trip, regex
      (/\d+/), recursion (fib(17)=1597), try/catch exceptions, Map, template literals
- [x] VERIFY LIVE (front A): `linux qjs jstest.js` -> sorted [1,3,5,8,9,17], reduce 43, evens [8],
      doubled, json roundtrip true, regex 17, fib(17)=1597, caught boom, map size 2, template 17*9=153,
      ALL JS FEATURES OK, exit 0 (build/jstest.png) -- QuickJS handles real-world JS, ZERO new syscalls
- [x] programs/jsasync.js: ES module `import * as os from "os"` + os.setTimeout(cb,10)
- [x] VERIFY LIVE (front B, MILESTONE): `linux qjs -m jsasync.js` -> "scheduling..." / "script body
      done" / "TIMER CALLBACK FIRED on Amni-Core!" exit 0 (build/jsasync.png) -- the async event loop
      fires the deferred timer (correct ordering), ZERO new kernel code (threads/epoll/timer surface
      already covers qjs's js_std_loop)
- [x] build_all.sh stages jstest.js + jsasync.js
- [x] NO kernel change (qjs + existing ~46 syscalls suffice) -> BOOTX64.EFI byte-identical to v2.78
      -> suite 5399/0 + test_linuxabi 40/40 carry over; boot_smoke PASS
- [x] changelog + architecture-map; engineering build v2.79.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (qjs + jstest.js + jsasync.js)
- [ ] NEXT: qjs reading stdin/REPL; a JS program doing real FS via std module (open/read/write a file);
      bigger workloads -> toward a JS app on Amni-Core -> Node-class -> Claude Code
