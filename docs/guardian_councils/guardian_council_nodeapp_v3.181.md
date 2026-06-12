# Guardian Council — v3.181.0: node composed app-logic milestone + the TTY-coupling diagnosis

Question: the WM desktop is complete (10 rungs); pivot toward actually running node/Electron. Find + close the next concrete node gap; demonstrate node runs real application logic.

## Architect
We investigated the node frontier directly. The Claude Code CLI (`node cli.js -p hi`) loads + enters ld.so but hangs in startup (a deep multi-gap arc: config, ICU, auth). child_process (spawnSync/execFileSync) prints sp-start then exits without a result — blocked on the parked CONCURRENT-FORK crown jewel. The honest, shippable move: demonstrate node executes a REAL composed application workflow (fs + JSON + crypto + Buffer) end-to-end, the prerequisite any node app (Claude Code/Electron) needs. Vote: ship a composed node-app verification, document the gaps.

## Sentinel
We TRIED a kernel rung first — implementing TIOCGWINSZ (0x5413) to return a real terminal size (a TUI verb Claude Code needs). It REGRESSED node: node uses TIOCGWINSZ success as a TTY signal, so making it succeed flipped node into a TTY-stdio path that isn't complete → node::PlatformInit (node.cc:661) aborted `err==0` (code 134). We REVERTED immediately (protect-bootability rule) and CONFIRMED node recovers (version-printed=True). The shipped change is therefore ZERO-kernel-risk: a node script + runner only → boot/node/every probe byte-identical by construction. Vote: revert the kernel change (done), ship only the node-script milestone, document the TTY finding.

## Scholar
Verify host-side: `node /thello_app.js` composes a real workflow — write a config object to /app.json (JSON.stringify), read it back (JSON.parse), reduce an array (sum), sha256 + hmac the data, Buffer.from + base64-encode the name — and asserts every result (sum===68, prime===17, buf.length===9, sha/hmac len===64, b64==="YW1uaS1jb3Jl"). Marker `nodeapp-17 ... ok=17`. This proves node runs composed multi-API app logic, not isolated probes. Vote: composed-workflow readback (ok=17) is the proof.

## Engineer
No kernel edit (the TIOCGWINSZ attempt is reverted from backup). thello_app.js added to fetch_node.sh's script generation; qnodeapp.ps1 runs `node /thello_app.js` and checks nodeapp-17 + ok=17. The io_uring probe (425) remains a benign ENOSYS (libuv falls back to epoll, node completes — exit 0). Vote: one node script + one runner, zero kernel risk.

## Pathfinder
Two real outcomes: (1) a VERIFIED milestone — node runs real composed application logic (fs/JSON/crypto/Buffer) on Amni-Core, exit 0; this is the floor every node app stands on. (2) a precise DIAGNOSIS — full node TTY support is a COUPLED change (TIOCGWINSZ + TCGETS + the TTY stdio write path must land together; TIOCGWINSZ alone aborts PlatformInit), which scopes the next human-overseen node-TTY effort exactly. child_process stays gated on the concurrent-fork crown jewel. Vote: ship nodeapp-17, log the TTY-coupling + child_process findings honestly.

## Verdict — UNANIMOUS
Ship `nodeapp-17` (node runs a composed fs+JSON+crypto+Buffer application workflow end-to-end, ok=17, exit 0) — a ZERO-kernel-risk milestone (node script + runner only) proving node executes real app logic, the prerequisite for Claude Code/Electron. The attempted TIOCGWINSZ kernel rung REGRESSED node (PlatformInit err==0 abort) and was REVERTED + confirmed recovered; the precise finding — node TTY is a coupled change, not a single ioctl — is documented as the next-step scope. child_process remains gated on the concurrent-fork crown jewel; io_uring(425) is a benign ENOSYS fallback. Re-verify qnode True/True + qreg ALL-REG-PASS (byte-identical, no kernel change).
