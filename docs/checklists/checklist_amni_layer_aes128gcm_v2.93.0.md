# Checklist — Amni-Layer/Linux: REAL AES-128-GCM wired into TLS v2.93.0

- [x] Guardian council (guardian_council_aes128gcm.md) + backups (*.v2.93.0.bak)
- [x] NEW src/kernel/aesgcm.c + include/amni_core/aesgcm.h: REAL AES-128 (FIPS-197 S-box + key
      expansion + 10 rounds) + GHASH (GF(2^128) bit-reflected R=0xe1) + GCM (J0/GCTR/tag);
      amni_aes128_block / amni_aes128_gcm_encrypt / amni_aes128_gcm_decrypt (auth-checked)
- [x] HOST-TEST tests/test_aesgcm.c -- ALL PASS bit-exact: FIPS-197 AES-128 block KAT (69c4e0d8..),
      GCM TC2 (ct 0388dace.. tag ab6e47d4..), GCM TC3 (64B, tag 4d5c2af3..), GCM TC4 (60B + 20B AAD,
      tag 5bc94fbc..), decrypt+auth, and TAMPER REJECTED
- [x] WIRE INTO TLS: tls.c includes aesgcm.h; ClientHello offers BOTH 0x1301 AES-128-GCM + 0x1303
      ChaCha20; amni_tls_wrap/unwrap branch on ctx->cipher_suite (AES-GCM: key16/iv12/tag16, AAD=5B
      record header, nonce=iv XOR seq); set_traffic_keys derives 16B key for AES-128-GCM (32B ChaCha)
- [x] build wiring: kernel/aesgcm in build_efi.sh OBJS + Makefile CORE_SRCS + all test lines linking
      tls.c; test_aesgcm in run_tests
- [x] build_all OK (BOOTX64.EFI 596992 bytes); run_tests green (5399 + test_aesgcm PASS + ALL 7 TLS
      tests STILL PASS + test_x509 PASS); boot_smoke PASS (4/4)
- [x] VERIFY LIVE -- AES-GCM RECORD PATH: scripts/qaesgcm_js.ps1 (openssl s_server -ciphersuites
      TLS_AES_128_GCM_SHA256 -www, valid cert) -> `linux qjs -m jshttps.js` -> `[tls] cert
      CN=localhost dates=valid -> accepted` -> `jshttps: fetched 3868 bytes over REAL TLS ... ALL OK`.
      The server offered ONLY AES-128-GCM, so this proves our AES-GCM TLS record path end-to-end.
- [x] VERIFY LIVE -- BACKWARD COMPAT: `linux qjs -m jsapi.js` -> example.com + jsonplaceholder still
      200 by name with the dual-cipher client (JSON parsed id=1). github STILL fails to negotiate even
      with AES-GCM offered -> HONEST finding: GitHub needs more than the cipher (ALPN/groups/exts), a
      future rung (noted in docs/aes_gcm_plan.md).
- [x] changelog + architecture-map + memory; engineering build v2.93.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64); commit + push PRIVATE github.com/Amnibro/Amni-Core
- [ ] NEXT (v2.94.0): why GitHub-class hosts still reject (add ALPN h2/http1.1 + maybe more groups);
      then chain-to-CA-root signature verification (embed roots + ECDSA-P256/RSA verify) -> a fully
      trusted authenticated API call from JS
