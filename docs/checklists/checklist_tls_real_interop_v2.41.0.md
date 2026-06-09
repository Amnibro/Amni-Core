# Checklist — Real TLS interop over a socket v2.41.0

- [x] Back up tls.c -> backups/tls.c.v2.41.0.bak
- [x] tls.c build_client_hello: offer ONLY TLS_CHACHA20_POLY1305_SHA256 (cipher list 2 bytes,
      one suite) -- honest: we only speak ChaCha20
- [x] tests/test_tls_net.c: Winsock client; connect 127.0.0.1:PORT; send_fn/recv_fn over the
      socket; amni_tls_client_handshake(host=localhost); send encrypted GET; read response
      records (unwrap each in order, skip post-handshake ct=22 NewSessionTicket), print
      decrypted HTTP/1. status line; PASS only on a real decrypted HTTP body
- [x] scripts/tls_net_test.sh: gen self-signed RSA cert (MSYS_NO_PATHCONV); openssl s_server
      -tls1_3 -ciphersuites TLS_CHACHA20_POLY1305_SHA256 -www; build+run test_tls_net; kill server
- [x] host-verify: REAL handshake vs OpenSSL 3.5.5 completed + decrypted "HTTP/1.0 200 ok"
      (3794 plaintext bytes) -- PASS
- [x] run_tests still green (5399 + 8 crypto/tls groups; net test is separate opt-in script)
- [x] build_all OK (BOOTX64.EFI 534528 bytes, trimmed ClientHello); boot_smoke PASS
- [x] changelog + architecture-map; version v2.41.0
- [x] refresh USB D:
- [ ] NEXT: in-VM coop_fetch_tick https path (pump cooperative TCP via send/recv cb) ->
      live `fetch https://...` in QEMU screenshot; then cert validation
