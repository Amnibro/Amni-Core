# Checklist — Amni-Layer/Linux: GitHub reached via JS + multi-connection TX-ring fix v2.94.0

- [x] Guardian council (guardian_council_multiconn_txring.md) + backups (*.v2.94.0.bak)
- [x] DIAGNOSED (openssl s_client + OS serial): api.github.com negotiates fine with our exact client
      profile (x25519+AES-128-GCM, no HRR/P-256/ALPN needed). Terminal `fetch https://api.github.com/`
      returned HTTP/1.1 200 + 2262B JSON. jsgh.js (GitHub alone, JS path) -> 200, Sectigo *.github.com
      cert, AES-128-GCM accepted. => AES-GCM (v2.93) unlocked GitHub; the cipher was never the gap.
- [x] ROOT CAUSE: the 3rd consecutive HTTPS connection failed (positional, not host-specific --
      proven by reorder). net_send never reclaimed SNP TX buffers -> TX ring fills after ~2
      connections -> transmit() fails -> 3rd SYN never sent.
- [x] FIX (efi_main.c): net_tx_reclaim() polls gSNP->get_status to recycle completed TX buffers
      before every transmit + retry-once (drain harder) if transmit fails. Plus net_drain_rx() before
      each connection (stale RX) + fetch.js retry (up to 3x, re-drains per attempt).
- [x] programs/jsgh.js (GitHub-alone JS proof); build_all stages jsgh.js
- [x] build_all OK (BOOTX64.EFI 596992 bytes); run_tests green (5399 + all groups); boot_smoke PASS (4/4)
- [x] VERIFY LIVE (THE FIX): scripts/qapi_js.ps1 -> `linux qjs -m jsapi.js` -> ALL THREE 200 in ONE run:
      github (zen "Non-blocking is better than blocking.", Sectigo cert) + example.com (Example Domain,
      Cloudflare) + jsonplaceholder (JSON id=1, WE1) -> `results -- github=true example.com=true
      jsonplaceholder=true`. A JS program made multiple real HTTPS API calls to multiple real
      providers in one run (build/jsapi.png). Also jsgh.js standalone (build via qghjs.ps1).
- [x] changelog + architecture-map + memory + aes_gcm_plan status; engineering build v2.94.0 (OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + jsgh.js); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.95.0): chain-to-CA-root signature verification (embed well-known root CA pubkeys +
      ECDSA-P256/RSA-PKCS1 verify of leaf->issuer) -> fully trusted certs; OR a JS HTTP client lib
      (headers/query/JSON helpers) toward a real authenticated API call
