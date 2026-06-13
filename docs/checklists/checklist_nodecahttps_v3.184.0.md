# Checklist — v3.184.0: CA-validated named HTTPS (the final net mile)

- [x] Scan: v3.183 = DNS-named HTTPS w/ rejectUnauthorized:false; v3.184 = full cert-chain VALIDATION (rejectUnauthorized:true) -> the secure HTTPS Claude Code needs for api.anthropic.com
- [x] DIAGNOSED before fixing: (1) tls.rootCertificates.length=144 (bundled store loads); (2) chain-depth probe = depth=4 (FULL chain received, leaf example.com <- Cloudflare TLS Issuing ECC CA 3, NOT truncated); (3) clock = 2026 (not a validity issue) -> conclusion: node's TLS context uses OpenSSL's default store (SSL_CERT_FILE/SSL_CERT_DIR, empty in our guest), not the bundled roots
- [x] Guardian council (docs/guardian_councils/guardian_council_nodecahttps_v3.184.md) — unanimous: stage a CA bundle + point node at it, zero kernel risk
- [x] Back up fetch_node.sh -> backups/fetch_node.sh.v3.184.bak (NO kernel file edited this iter)
- [x] FIX (env-only, ZERO kernel change): stage the host's certifi cacert.pem (272441 bytes Mozilla bundle) at guest /etc/ca.pem; add SSL_CERT_FILE=/etc/ca.pem + NODE_EXTRA_CA_CERTS=/etc/ca.pem to /etc/amni_env (the loader-injected env file, proven by thello7; existing AMNIENV/ANTHROPIC_API_KEY preserved)
- [x] thello_cahttps.js: https.get example.com DEFAULT rejectUnauthorized (true); marker nodecahttps-17; qnodecahttps.ps1 verifies
- [x] Build: build_all + fetch_node (stages ca.pem + env; kernel byte-identical to v3.183)
- [x] VERIFIED `node /thello_cahttps.js`: `nodecahttps-17 ca-validated-named-https status=200 host=example.com bytes=559 ok=17` + exit 0 = node validated the real cert chain against the staged bundle + fetched the page
- [x] NO regression (NO kernel change): qnodecahttps True/200 + qnode True/True + qnodewan nodewan-17 (rejectUnauthorized:false still works) + qforkexec9 TLS 200 all green
- [x] full qreg ALL-REG-PASS + every probe True (standalone qnode disproves any version cold-compile flake; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.183.0 -> 3.184.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = validated against the staged Mozilla bundle; api.anthropic.com auth + CLI startup arc remain the app frontier) + pushed origin/master
- [x] memory file updated
