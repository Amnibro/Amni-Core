# Guardian Council — TLS transcript hash + Finished (v2.35.0)

**Task:** The running handshake transcript hash + Finished verify_data — the last crypto blocks.

- **Architect:** Wrap the existing incremental SHA-256 on the ctx. Make the hash
  NON-DESTRUCTIVE (copy the state, finalize the copy) — TLS needs intermediate hashes
  (server Finished uses the hash through CertVerify; client Finished includes the server
  Finished). Finished helpers reuse Expand-Label + HMAC (already verified).
- **Sentinel:** Hash the handshake-message BODIES (type+len+content), NOT the record
  headers. Verify against RFC 8448's hello hash with the RFC's EXACT CH+SH bytes — that
  also proves the wire format is right. Determinism + non-destructiveness explicitly tested.
- **Scholar:** RFC 8446 §4.4.4: finished_key = Expand-Label(traffic_secret,"finished","",
  Hash.length); verify_data = HMAC(finished_key, Transcript-Hash(messages…)).
- **Engineer:** Transcribe RFC 8448 CH+SH field-by-field (segmented string literals) so a
  byte error is obvious; the 860c06ed match is the proof.
- **Pathfinder:** Crypto blocks for the whole handshake are now done. Next: sequence them
  over the live socket (decrypt the flight, Finished, app keys) + the EFI fetch path.

**Verdict (5/5):** Add transcript + Finished helpers, verify vs RFC 8448 hello hash.
Ship v2.35.0. Honest about the live record-flow sequencing left.
