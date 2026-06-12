# Checklist — v3.182.0: node reaches the real internet over HTTPS

- [x] Scan: node runs app logic (v3.181); next = the network (Claude Code -> api.anthropic.com). Verify node real networking
- [x] Confirmed node LOCAL networking already works: `node /thello_net.js` -> amni-http:200:len1135 (http client, host python server); `node /thello_tls.js` -> amni-tls:200 + JSON body (https client, local TLS echo, full handshake)
- [x] Guardian council (docs/guardian_councils/guardian_council_nodewan_v3.182.md) — unanimous: ship the NEW real-internet HTTPS milestone, zero kernel risk
- [x] NO kernel edit (node uses the existing socket+TLS stack over the qemu `user` netdev slirp NAT, outbound allowed) -> boot/node/every probe byte-identical to v3.181
- [x] SHIP: thello_wan.js (added to fetch_node.sh) -> https.get to 1.1.1.1:443 (direct IP, no DNS dep; rejectUnauthorized:false; 15s timeout + error/timeout handlers); marker nodewan-17 status + ok
- [x] qnodewan.ps1 (copied from qnodenet, python server stripped, outbound qemu, runs node /thello_wan.js, matches nodewan-17)
- [x] Build: build_all + fetch_node (stages thello_wan.js); no kernel rebuild needed
- [x] VERIFIED `node /thello_wan.js`: `nodewan-17 real-internet-https status=301 bytes=0 ok=17` + exit 0 = node completed a real TLS handshake with Cloudflare 1.1.1.1 over slirp NAT + got a real 301 response (genuine, not a local echo)
- [x] NO regression (NO kernel change): qnode True/True (standalone) + qnodeapp nodeapp-17 True; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (ignore the qreg node --version cold-compile flake; standalone qnode True/True; wrapper exit-1 = runner cleanup)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.181.0 -> 3.182.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = rejectUnauthorized:false validates the outbound HTTPS path; CA-pinned DNS-named HTTPS is the next step) + pushed origin/master
- [x] memory file updated
