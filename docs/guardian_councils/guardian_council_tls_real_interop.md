# Guardian Council — Real TLS interop over a socket (v2.41.0)

**Task:** Prove `amni_tls_client_handshake` completes a REAL TLS 1.3 handshake against a
third-party server (OpenSSL s_server) over a real TCP socket, and decrypts real HTTP back —
the interop gate before in-VM network wiring. Also: trim ClientHello to the cipher we can
actually speak.

- **Architect:** A host test (Winsock) implements send_fn/recv_fn over a real socket and runs
  the SAME driver the OS uses. This validates the protocol against OpenSSL's real ServerHello
  / EncryptedExtensions / Certificate / CertVerify / Finished flight + real record sizes +
  post-handshake NewSessionTickets — things our own stub can't exercise. The driver is
  unchanged; only the I/O callbacks differ from the in-VM path (sockets vs cooperative TCP).
- **Sentinel:** Be honest — this is a HOST socket against a LOCAL server, not the OS's own
  network stack yet. If it doesn't actually connect/handshake, say so; never print PASS without
  a real decrypted HTTP/1. line. Skip cert validation (folded opaque) — flag it. After the
  handshake, every received record must still be unwrapped IN ORDER (seq tracks), including
  NewSessionTicket (ct=22) records we skip, or the app-data seq desyncs.
- **Scholar:** We implement only TLS_CHACHA20_POLY1305_SHA256, so the ClientHello must offer
  ONLY that — offering AES we can't decrypt is a latent failure against AES-preferring servers.
  Our signature_algorithms already include rsa_pss_rsae_sha256, so an RSA s_server cert signs
  fine (we don't verify it, but the server needs an offered alg to proceed).
- **Engineer:** Orchestrate with openssl s_server -tls1_3 -ciphersuites
  TLS_CHACHA20_POLY1305_SHA256 -www (self-signed RSA cert), then the Winsock client runs the
  driver, sends an encrypted GET, and prints the decrypted HTTP status line. ws2_32 links with
  clang. Verified host-side; the run_tests suite stays self-contained (network test is a
  separate opt-in script, not wired into the hermetic suite).
- **Pathfinder:** Passing this means the protocol logic is correct against the real world —
  the remaining work for an in-VM `fetch https://` is purely the cooperative-socket pumping of
  send_fn/recv_fn through coop_fetch_tick. Cert validation still deferred.

**Verdict (5/5):** Trim ClientHello to ChaCha20-only; add a real-socket OpenSSL-interop host
test + orchestration script. Ship v2.41.0. Honest that this is host-socket interop, not yet
the OS network stack, and that cert validation is skipped.
