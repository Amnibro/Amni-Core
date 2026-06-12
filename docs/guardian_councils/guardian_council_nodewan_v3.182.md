# Guardian Council — v3.182.0: node reaches the real internet over HTTPS

Question: node runs composed app logic (v3.181). The next step toward running Claude Code is the network — node must reach api.anthropic.com over HTTPS. Verify node makes a real outbound HTTPS request through Amni-Core's network stack.

## Architect
We mapped node's networking first: node's HTTP client already works (`node /thello_net.js` -> amni-http:200:len1135 from a host python server) and node's HTTPS client already works against a local TLS echo server (`node /thello_tls.js` -> amni-tls:200 + JSON body, full TLS handshake). The genuinely NEW capability is reaching the REAL internet — node connecting OUT through qemu's slirp NAT to a real public host over TLS. Vote: test node https.get to a real internet IP.

## Sentinel
ZERO kernel change — node uses the existing socket (socket/connect/send/recv over g_syscall_ctx->tcp_*) + TLS stack over the qemu `user` netdev (slirp, no `restrict`, outbound allowed). So boot/node/every probe is byte-identical to v3.181 by construction; this is a node-script + runner addition only. We use a direct IP (1.1.1.1:443) to isolate the test to outbound-TCP + TLS (no DNS dependency) and rejectUnauthorized:false (a real handshake without pinning a CA by-IP). Vote: YES, zero-risk, IP-direct to avoid DNS flakiness.

## Scholar
Verify host-side: `node /thello_wan.js` does https.get to 1.1.1.1:443 and prints the real response status + byte count. A status > 0 means node completed a TLS handshake with the REAL Cloudflare server and received a real HTTP response (301 = Cloudflare's redirect — a genuine answer, not a local echo). Marker `nodewan-17 real-internet-https status=301 bytes=0 ok=17` + exit 0. This proves node reaches the real internet over HTTPS through Amni-Core. Vote: real-host status readback (status>0 + exit 0) is the proof.

## Engineer
No kernel edit. thello_wan.js added to fetch_node.sh's script-gen (https.get 1.1.1.1, rejectUnauthorized:false, 15s timeout, error + timeout handlers). qnodewan.ps1 boots qemu with the outbound `user` netdev (no local server) + runs `node /thello_wan.js` + matches nodewan-17 status. io_uring(425) remains a benign ENOSYS fallback. Vote: one node script + one runner, zero kernel risk.

## Pathfinder
This is the network milestone the whole Claude-Code goal hinges on: node makes an outbound HTTPS request to a real public server, completing a real TLS handshake with a real CA's certificate, over Amni-Core's slirp-NATed network. With node already doing fs + crypto + JSON + Buffer (v3.181) AND now real-internet HTTPS, node has the runtime + the network to reach api.anthropic.com. Honest scope: this validates the OUTBOUND HTTPS path with rejectUnauthorized:false; full CA-pinned validation to a named host (DNS + the real CA bundle) is the next step. Vote: ship nodewan-17, it's the network floor for Claude Code.

## Verdict — UNANIMOUS
Ship `nodewan-17` (node reaches the real internet over HTTPS): `node /thello_wan.js` does https.get to 1.1.1.1:443 through qemu's slirp NAT, completes a real TLS handshake with Cloudflare, and gets a real 301 response (status>0, ok=17, exit 0) — the literal outbound-HTTPS capability Claude Code needs for api.anthropic.com. ZERO kernel change (node script + runner only) -> boot/node/every probe byte-identical to v3.181. We first confirmed node's local HTTP (200/1135B) + local HTTPS (200/JSON) clients also work. Honest next step: CA-pinned HTTPS to a DNS-named host (resolv.conf + the real CA bundle). Re-verify qnode True/True + qnodeapp + qreg ALL-REG-PASS.
