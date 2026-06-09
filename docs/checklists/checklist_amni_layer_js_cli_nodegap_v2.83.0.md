# Checklist — Amni-Layer/Linux: JS CLI (scriptArgs) + Node-gap survey v2.83.0

- [x] Guardian council (brief) + backups (build_all.sh *.v2.83.0.bak)
- [x] programs/jscli.js (Write tool): reads `scriptArgs`, dispatches add/mul/wc, acts on the args
- [x] VERIFY LIVE (MILESTONE A): `linux qjs -m jscli.js add 17 136` -> scriptArgs =
      ["jscli.js","add","17","136"], add(17,136) => 153, "a JS CLI acting on real command-line args
      works on Amni-Core", exit 0 (build/jscli.png) -- the full argv->linux cmd->qjs->JS->action pipeline
      (what every CLI incl Claude Code uses)
- [x] NODE GAP SURVEY: docs/node_gap.md -- what real Node needs (V8+PROT_EXEC JIT, libuv[have prims],
      networking sockets[have in-kernel TLS, NOT exposed], crypto) + path options; RECOMMENDATION =
      expose socket syscalls backed by our in-kernel DNS->TCP->TLS so JS can make HTTPS requests (the
      north-star telemetry enabler), keep QuickJS, revisit Node/txiki.js later
- [x] NO kernel change -- qjs scriptArgs ride the existing argv threading; BOOTX64.EFI byte-identical
      -> suite 5399/0 + test_linuxabi 40/40 carry over; boot_smoke PASS
- [x] build_all.sh stages jscli.js
- [x] changelog + architecture-map; engineering build v2.83.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (jscli.js)
- [ ] NEXT (aimed by node_gap.md): expose socket(41)/connect(42)/send/recv backed by the in-kernel
      TCP/TLS stack -> a JS/C HTTPS client fetches a real URL on Amni-Core -> JS network -> telemetry
