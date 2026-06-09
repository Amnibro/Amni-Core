# Checklist — Real TLS 1.3 record keying v2.38.0

- [x] Back up tls.c, tls.h -> backups/*.v2.38.0.bak
- [x] tls.h: ctx += key_out[32]/iv_out[12]/key_in[32]/iv_in[12]; decl
      amni_tls_set_traffic_keys(ctx, send_secret, recv_secret)
- [x] tls.c: tls_nonce(iv,seq,nonce) = iv XOR (0^4||seq_be64); wrap uses key_out/iv_out/
      seq_out; unwrap uses key_in/iv_in/seq_in; amni_tls_set_traffic_keys derives
      key(32)+iv(12) per direction via Expand-Label + resets seqs; removed stale hs_key comment
- [x] tests/test_tls_record.c: iv_out from s_hs == 5d313eb2671276ee13000b30; iv_in from
      s_ap == cf782b88dd83549aadf1e984 (RFC 8448, cipher-independent); 3-record sequenced
      client->server round-trip; fresh receiver rejects record #2 at seq 0; directional sep. 6/6
- [x] host-verify (6/6) + test_tls_aead stays green (zero-key init path)
- [x] run_tests.sh: build+run test_tls_record
- [x] build_all OK (BOOTX64.EFI 504832 bytes); run_tests green (5399 + seg32 + 5 PE-run +
      7 crypto/tls tests)
- [x] boot_smoke PASS
- [x] changelog + architecture-map; version v2.38.0
- [x] refresh USB D:
- [ ] NEXT: handshake state-machine driver (decrypt flight, verify server Finished, switch
      app keys) self-roundtrip; then add tls.c/x25519.c to BOOTX64.EFI + coop_fetch_tick https
