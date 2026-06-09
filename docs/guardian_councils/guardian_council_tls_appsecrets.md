# Guardian Council — TLS master secret + application traffic secrets (v2.37.0)

**Task:** Derive the TLS 1.3 master secret + client/server application traffic
secrets + application write key/iv — the final crypto block before sequencing the
live handshake flight.

- **Architect:** Reuse the proven primitives — master = HKDF-Extract(Derive(handshake,
  "derived",""), 0); c/s ap traffic = Expand-Label(master, "c ap traffic"/"s ap traffic",
  transcript_hash). Store hs_secret + master + c/s_ap on the ctx so the live flight can
  call one amni_tls_application_secrets(ctx, transcript_hash). Key/iv reuse the already
  RFC-verified amni_tls_traffic_key_iv.
- **Sentinel:** The transcript-hash-through-server-Finished input is disputed in my notes
  (a prior note had the wrong server-ap IV too). Do NOT trust a transcribed hash blindly:
  feed it through Expand-Label and assert the OUTPUT equals the well-known c/s ap traffic
  secrets. Expand-Label is bit-sensitive, so a correct output proves the input hash. That
  makes the test self-validating on the one value I can't fully trust.
- **Scholar:** RFC 8446 §7.1 key schedule: derive "derived" off Handshake-Secret with the
  empty-string hash, HKDF-Extract with 0-IKM → Master-Secret; then Derive-Secret(Master,
  "c ap traffic"/"s ap traffic", ClientHello..server Finished). RFC 8448 publishes every
  value; chain from the ECDHE shared secret so the WHOLE schedule is exercised end to end.
- **Engineer:** Verified the RFC 8448 vectors against the raw text (server ap iv =
  cf782b88dd83549aadf1e984, NOT the a324d820 in my stale note; server ap key
  9f02283b6c9c07efc26bb9f2ac92e356; transcript hash 9608102a..000eaada..83df13). The test
  chains: key_schedule(ecdhe,hello_hash)→handshake_secret (assert), master (assert),
  c/s ap (assert — this validates the transcript hash), server+client key/iv (assert).
- **Pathfinder:** With this, the entire RFC 8448 1-RTT key schedule is reproduced byte-exact
  from the raw ECDHE secret to the application write keys. Next: sequence it over the live
  socket (decrypt the flight, server Finished, switch to app keys) + the EFI fetch path.

**Verdict (5/5):** Add master-secret + app-traffic-secret + ctx application-secrets helpers;
verify the full chain vs RFC 8448 (ECDHE → app write keys). Ship v2.37.0 (skip 2.36 — has a
6). Honest about the live record-flow sequencing still ahead.
