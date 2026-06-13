# Checklist — v3.185.0: node reaches the real api.anthropic.com

- [x] Scan: net stack complete (DNS + CA-validated HTTPS); prove the end-to-end goal -- node reaches the ACTUAL api.anthropic.com
- [x] Guardian council (docs/guardian_councils/guardian_council_nodeapi_v3.185.md) — unanimous: real POST to the real endpoint, zero kernel risk
- [x] NO kernel edit (node uses the existing complete net stack from v3.182-184) -> boot/kernel/every probe byte-identical to v3.184
- [x] SHIP: thello_api.js (fetch_node.sh) -> https.request POST api.anthropic.com/v1/messages with Claude headers (x-api-key=$ANTHROPIC_API_KEY dummy, anthropic-version:2023-06-01, content-type, content-length) + body {model,max_tokens:16,messages:[{role:user,content:hi}]}; parse status + error.type; marker nodeapi-17
- [x] qnodeapi.ps1 (outbound qemu, runs node /thello_api.js, matches nodeapi-17 status/errtype)
- [x] Build: build_all + fetch_node (stages thello_api.js; kernel byte-identical to v3.184)
- [x] VERIFIED `node /thello_api.js`: `nodeapi-17 real-claude-api status=401 errtype=authentication_error len=130 ok=17` + exit 0 = node POSTed to the REAL api.anthropic.com over validated TLS + got a genuine 401 authentication_error JSON from Anthropic's servers (the only dummy element = the key; with a real key -> 200 + completion)
- [x] NO regression (NO kernel change): qnodeapi True/401 + qnode True/True + qnodecahttps 200 + qnodewan 301 + qforkexec9 TLS 200 all green
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.184.0 -> 3.185.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = 401 with a dummy key proves endpoint+TLS+response; a real key -> 200+completion; CLI startup arc remains for the full Claude Code) + pushed origin/master
- [x] memory file updated
