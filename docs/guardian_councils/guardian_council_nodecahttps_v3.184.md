# Guardian Council — v3.184.0: CA-validated named HTTPS (the final net mile)

Question: v3.183 made node resolve a name and handshake to a host, but rejectUnauthorized:true hit UNABLE_TO_GET_ISSUER_CERT_LOCALLY. Make node VALIDATE the real cert chain — the secure HTTPS Claude Code needs for api.anthropic.com.

## Architect
We diagnosed before fixing. (1) tls.rootCertificates.length = 144 → node's bundled root store loads. (2) A chain-depth probe showed depth=4 → node received the FULL chain (leaf example.com ← Cloudflare TLS Issuing ECC CA 3 ← …), NOT truncated. (3) The clock reads 2026 → not a validity-window issue. Yet validation failed. Conclusion: node's TLS context isn't consulting the bundled store during the handshake (node built with --openssl-use-def-ca-store uses OpenSSL's SSL_CERT_FILE/SSL_CERT_DIR — empty in our guest). Fix: stage a real CA bundle + point node at it. Vote: stage cacert.pem + SSL_CERT_FILE/NODE_EXTRA_CA_CERTS.

## Sentinel
ZERO kernel change — the fix is staging the host's certifi cacert.pem (272 KB Mozilla bundle) at the guest /etc/ca.pem + adding SSL_CERT_FILE=/etc/ca.pem and NODE_EXTRA_CA_CERTS=/etc/ca.pem to /etc/amni_env (the env file the loader already injects, proven by thello7). So boot/kernel/every probe is byte-identical to v3.183 by construction. The new env vars only affect TLS cert validation: node TLS now validates against the bundle (strictly better); non-TLS and rejectUnauthorized:false paths are unchanged (qnodewan/qnodenet/qforkexec7/9 stay green). The existing AMNIENV/ANTHROPIC_API_KEY env vars are preserved (thello7 still passes). Vote: YES, zero-kernel-risk, env-only.

## Scholar
Verify host-side: `node /thello_cahttps.js` does https.get to example.com with DEFAULT rejectUnauthorized (TRUE) — node resolves the name, connects, completes the TLS handshake, AND validates the cert chain against the staged bundle → `nodecahttps-17 ca-validated-named-https status=200 host=example.com bytes=559 ok=17` + exit 0. status=200 under full validation proves the complete secure-HTTPS path. The diagnostic ladder (144 roots, depth=4, clock 2026) precisely scoped the cause to the trust-store wiring. Vote: validated-200 readback is the proof.

## Engineer
fetch_node.sh: stage $CACERT (certifi cacert.pem) → $P/etc/ca.pem; append SSL_CERT_FILE=/etc/ca.pem + NODE_EXTRA_CA_CERTS=/etc/ca.pem to /etc/amni_env. thello_cahttps.js: rejectUnauthorized default (true), marker nodecahttps-17. qnodecahttps.ps1 verifies. No .c edit. Vote: stage the bundle + two env vars + the validated script.

## Pathfinder
This is the last networking mile: node now makes a FULLY-VALIDATED HTTPS request to a named host — DNS + outbound + TLS handshake + real CA-chain validation. That is exactly, end-to-end, what Claude Code does to securely reach api.anthropic.com. node has the runtime (v3.181), the network (v3.182), DNS (v3.183), and now trusted TLS (v3.184). Honest scope: validated against the staged Mozilla bundle (the standard trust store); api.anthropic.com itself (auth + the CLI startup arc) remains the app-level frontier. Vote: ship nodecahttps-17.

## Verdict — UNANIMOUS
Ship `nodecahttps-17` (node does CA-validated HTTPS to a named host): diagnosed (144 roots load, full depth-4 chain received, clock 2026) that node's TLS context uses OpenSSL's default store, then staged the host's certifi cacert.pem at /etc/ca.pem + wired SSL_CERT_FILE/NODE_EXTRA_CA_CERTS via /etc/amni_env. VERIFIED `node /thello_cahttps.js` → status=200 from example.com under full validation. ZERO kernel change → byte-identical to v3.183; env-only, the rejectUnauthorized:false + non-TLS paths unchanged. node now has trusted end-to-end HTTPS — the secure path to api.anthropic.com. Re-verify qnodecahttps/qnode/qnodewan/qforkexec7/9 + qreg ALL-REG-PASS.
