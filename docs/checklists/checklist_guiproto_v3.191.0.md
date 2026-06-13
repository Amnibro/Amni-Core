# Checklist — v3.191.0: a display protocol (guiproto-17)

- [x] Scan: pick biggest real GUI move without forcing crown jewels → display protocol over AF_UNIX (socketpair + vfork + WM ioctls), NO kernel change
- [x] Guardian council (docs/guardian_councils/guardian_council_guiproto_v3.191.md) — unanimous: ship guiproto-17, zero kernel edits
- [x] WRITE programs/guiproto.c — freestanding (-nostdlib): socketpair(AF_UNIX,STREAM) + fork; CLIENT (child) serializes a wire protocol (HELLO magic / CREATE w,h,bg / FILL x,y,w,h,col / TEXT x,y,col,str / COMMIT / BYE) as fixed 40-byte records into the socket, exits; SERVER (parent) drains the socket, parses records, drives the WM (present to create the window+id, fill/text via ioctls), samples the framebuffer to confirm a protocol-driven FILL became a real pixel
- [x] NO kernel edit → kernel byte-identical to v3.190 (build_efi not required; build_all + fetch_node only)
- [x] programs/build.sh compiles guiproto (freestanding, like guirender); programs/build_all.sh stages it in the `for f in` list
- [x] qguiproto.ps1 (serial) + qguiproto_shot.ps1 (screenshot)
- [x] Build: bash scripts/build_all.sh + bash scripts/fetch_node.sh
- [x] VERIFY `linux /guiproto`: `guiproto-17 ...` marker (handshake ok + window created + N records applied + fb pixel == fill color) + SCREENSHOT (build/guiproto.png): a window drawn entirely from wire-protocol commands
- [x] SCREENSHOT delivered to the maintainer
- [x] NO regression (NO kernel change): qguiproto + qguirender + qnode True/True + qglibc(gecho) all green; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any cold-compile flake)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.190.0 → 3.191.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = client+server forked from one harness, communicate solely over the socket wire) + push origin/master
- [x] memory file updated
