# Guardian Council — live in-VM https fetch (v2.42.0)

**Task:** Wire `amni_tls_client_handshake` into the OS's own network stack so
`fetch https://host:port/path` performs a real TLS 1.3 handshake + encrypted GET +
decrypt over the e1000/usernet NIC, live in QEMU.

- **Architect:** The existing `fetch` is a per-tick raw-TCP state machine (net_send_tcp /
  net_check_tcp); the TLS driver is blocking (recv-exactly-N). Bridge them with a small
  TCP-stream shim: once TCP is ESTABLISHED, run the whole TLS exchange synchronously in a
  bounded busy-loop. send_fn segments + net_send_tcp(PSH|ACK); recv_fn drains a byte buffer
  fed by net_check_tcp (which polls the NIC directly, so spinning moves packets), ACKing
  in-order data. A stall_ms(1)-paced watchdog bounds each recv to ~5 s.
- **Sentinel:** Honest tradeoff: the handshake runs synchronously, so the UI freezes for a
  few hundred ms during the fetch — acceptable, noted. No TCP retransmit / no out-of-order
  reassembly (local usernet delivers in order) — noted. Entropy is rdtsc-seeded (weak) —
  noted; fine for a controlled test, NOT for real secrecy. Cert is STILL not validated —
  print "cert NOT verified" on screen. If it doesn't actually connect in-VM, say how far it got.
- **Scholar:** TLS 1.3 over TCP: records span segments, so the stream shim must reassemble a
  contiguous byte stream and feed the driver exactly-N. Post-handshake the server sends
  NewSessionTicket (inner ct=22) before the HTTP app-data (ct=23) — skip ct=22, keep recv
  sequence in lockstep (every record unwrapped in order).
- **Engineer:** Verify against a controlled local `openssl s_server -tls1_3 -ciphersuites
  TLS_CHACHA20_POLY1305_SHA256 -www` on the host (reachable from the guest at usernet
  10.0.2.2:PORT). Drive `dhcp` then `fetch https://10.0.2.2:PORT/` over serial; screenshot the
  decrypted HTTP. The host test_tls_net already proved the driver vs OpenSSL — this proves the
  in-OS shim. If full decrypt is flaky in-VM, land a serial-traced sub-step (CH sent / SH recv /
  handshake OK) + note remaining.
- **Pathfinder:** This is the headline: a from-scratch OS doing real HTTPS over its own stack.
  After it: cert validation (x509.c exists), fetch->DIB blit, then amni-browse plumbing.

**Verdict (5/5):** Add the https:// branch + TCP-stream shim + synchronous TLS run; verify
live in QEMU vs a local OpenSSL ChaCha20 server with a screenshot. Ship v2.42.0. Honest about
synchronous UI freeze, weak entropy, no retransmit, and unverified cert.
