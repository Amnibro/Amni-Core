# Checklist — Amni-Layer/Linux: JavaScript real filesystem I/O (QuickJS std) v2.80.0

- [x] Guardian council (brief) + backups (build_all.sh *.v2.80.0.bak)
- [x] programs/jsfile.js (ES module): std.open(path,"w") + f.puts + close (flush to FS) -> reopen
      std.open(path,"r") + readAsString -> verify content round-trip
- [x] VERIFY LIVE (MILESTONE): `linux qjs -m jsfile.js` -> wrote jsout.txt from JS, read it back
      ("Rao! ... written by JavaScript ... sum 1..17 = 153 (written from JS)"), round-trip ALL OK,
      exit 0 (build/jsfile.png) -- JavaScript reads+writes real files on the OS FS
- [x] NO kernel change -- QuickJS std module (fopen/fwrite/fread/fclose) maps onto existing syscalls
      (sys_open write-mode + flush-on-close, readv, fstat); BOOTX64.EFI byte-identical to v2.78/79
      -> suite 5399/0 + test_linuxabi 40/40 carry over; boot_smoke PASS
- [x] build_all.sh stages jsfile.js
- [x] changelog + architecture-map; engineering build v2.80.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (jsfile.js)
- [ ] NEXT: a JS "tool" combining file I/O + compute (e.g. read a file, transform, write result) OR
      qjs running a multi-file JS program (import a local .js module) -> toward a real JS app / Node-class
