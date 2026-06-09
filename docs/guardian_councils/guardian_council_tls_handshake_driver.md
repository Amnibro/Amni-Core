# Guardian Council — TLS 1.3 client handshake driver (v2.39.0)

**Task:** Sequence the full TLS 1.3 client handshake over a socket abstraction —
`amni_tls_client_handshake(ctx, sni, io, send, recv)` — on top of the real record layer.
The last piece before a live `https://` fetch.

- **Architect:** A single blocking driver with send/recv callbacks (recv reads exactly N
  bytes) keeps the I/O model pluggable: an in-memory pipe for the host test, a TCP socket
  for the EFI fetch. Reassemble handshake messages (4-byte type+len24 header) from possibly-
  many encrypted records, compacting the buffer per consumed message so memory stays bounded.
  Large buffers static (single fetch at a time) to spare the firmware stack.
- **Sentinel:** Order is everything. The server Finished is verified against the transcript
  hash taken BEFORE the Finished is folded in; only then is it folded in (so the client
  Finished + app secrets use the through-server-Finished hash). Skip ChangeCipherSpec (ct=20)
  records; fail on Alert (ct=21); reject an inner content-type that isn't handshake. Cert /
  CertVerify are folded into the transcript OPAQUELY — cert-chain validation is SKIPPED for
  now (honest note; a privacy OS must add it before trusting the wider web).
- **Scholar:** RFC 8446 §4.4: server Finished verify_data = HMAC(finished_key(s_hs),
  Transcript(CH..CertVerify)); client Finished = HMAC(finished_key(c_hs), Transcript(CH..
  serverFinished)); application secrets derive off Transcript(CH..serverFinished). Client
  Finished is NOT in that transcript (it feeds only resumption/exporter, which we don't need).
- **Engineer:** Verify by SELF-ROUNDTRIP — the test plays server with ChaCha20-Poly1305
  throughout (no AES-GCM yet): builds ServerHello+key_share, an encrypted EE/Cert/CertVerify/
  Finished flight (multi-record, to exercise reassembly + CCS skip), then asserts the client
  accepts the server Finished, client and server arrive at identical c/s app secrets, the
  server verifies the client Finished, and a post-handshake app record round-trips both ways.
- **Pathfinder:** This makes the handshake real end to end in-process. Next: wire tls.c +
  x25519.c into BOOTX64.EFI and the coop_fetch_tick https path for a live fetch (ChaCha20-
  only until AES-GCM lands; cert validation skipped with an honest note).

**Verdict (5/5):** Build the client handshake driver on the real record layer; verify by a
ChaCha20-Poly1305 self-roundtrip (accept server Finished + app-secret agreement + client
Finished verified + app-data both ways). Ship v2.39.0. Honest about skipped cert validation,
no-padding assumption, ChaCha20-only, and host (not yet EFI) wiring.
