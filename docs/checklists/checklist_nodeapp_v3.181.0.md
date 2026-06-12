# Checklist — v3.181.0: node composed app-logic milestone + TTY-coupling diagnosis

- [x] Scan: WM complete (10 rungs); pivot to RUNNING node/Electron -> investigate the node frontier, close/diagnose the next gap
- [x] Investigate: Claude CLI (`node cli.js -p hi`) hangs in startup (deep multi-gap arc); child_process (spawnSync/execFileSync) blocked on the CONCURRENT-FORK crown jewel (sp-start then exit, no result); io_uring(425) = benign ENOSYS (libuv falls back)
- [x] ATTEMPTED kernel rung: TIOCGWINSZ (0x5413) -> return a real winsize (TUI verb). REGRESSED node: node uses TIOCGWINSZ success as a TTY signal -> flips into incomplete TTY-stdio -> node::PlatformInit (node.cc:661) abort err==0 (code 134)
- [x] REVERTED linuxabi.c from backups/linuxabi.c.v3.181.bak + rebuilt + CONFIRMED node recovers (qnode version-printed=True). Cleaned up winsz.c/qwinsz.ps1/build entries
- [x] Guardian council (docs/guardian_councils/guardian_council_nodeapp_v3.181.md) — unanimous: ship the zero-risk node milestone, document the TTY-coupling finding
- [x] SHIP (zero kernel risk): thello_app.js (added to fetch_node.sh) composes fs.writeFileSync/readFileSync + JSON.stringify/parse + Array.reduce + crypto sha256 + hmac + Buffer.from + base64; asserts sum===68 && prime===17 && buf.length===9 && sha/hmac.length===64 && b64==="YW1uaS1jb3Jl"; marker nodeapp-17 ok=17
- [x] qnodeapp.ps1 runs `node /thello_app.js`, checks nodeapp-17 + ok=17
- [x] Build: kernel reverted+rebuilt (BOOTX64.EFI 795136, byte-identical to v3.180) + build_all + fetch_node (stages thello_app.js)
- [x] VERIFIED `node /thello_app.js`: `nodeapp-17 composed-app fs+json+crypto+buffer sum=68 sha8=c4da9074 hmac8=33d498d4 b64=YW1uaS1jb3Jl ok=17` + exit 0 (io_uring 425 = benign fallback)
- [x] NO regression (NO kernel change -> byte-identical to v3.180): qnode True/True (recovered after revert) + qwmsnap + qwmkbd True; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (wrapper exit-1 = runner cleanup; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated (HONEST: milestone = node runs composed app logic; the TTY rung was reverted + diagnosed)
- [x] VERSION bump 3.180.0 -> 3.181.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = TIOCGWINSZ reverted, node TTY is a coupled change; child_process gated on crown jewel) + pushed origin/master
- [x] memory file updated
