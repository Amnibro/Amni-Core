# Checklist — Amni-Layer/Linux: a real multi-module JS application (QuickJS) v2.82.0

- [x] Guardian council (brief) + backups (build_all.sh *.v2.82.0.bak)
- [x] programs/util.js (export clamp/range/sum), programs/store.js (export class Store + toJSON),
      programs/app.js (import from both + std; build data, JSON-serialize, persist, reload, verify)
      -- all written with the Write tool (clean \n escapes)
- [x] VERIFY LIVE (MILESTONE): `linux qjs -m app.js` -> built 17 items via util.range sum=153,
      saved store to app.json (54 bytes), loaded 4 keys (count=17 sum=153 clamped=17 name=Amni-Core),
      multi-module JS app ALL OK, exit 0 (build/app.png)
- [x] NOTE: first run typed "linuxqjs" (serial dropped a space) -> re-ran clean (transient typing
      glitch, not an OS issue)
- [x] NO kernel change -- qjs module loader + std ride existing syscalls; BOOTX64.EFI byte-identical
      -> suite 5399/0 + test_linuxabi 40/40 carry over; boot_smoke PASS
- [x] build_all.sh stages util.js + store.js + app.js
- [x] changelog + architecture-map; engineering build v2.82.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (util.js + store.js + app.js)
- [ ] NEXT: a richer JS app (more modules / a tiny CLI that takes args via scriptArgs and acts on a
      file) OR start mapping what real Node needs vs QuickJS -> toward Node-class / Claude Code
