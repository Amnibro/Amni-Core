# Guardian Council — Real TLS 1.3 record keying (v2.38.0)

**Task:** Replace the placeholder record protection (single zero `hs_key`, zero-IV
nonce) with real TLS 1.3 directional keying — per-direction ChaCha20 key + static IV,
per-record nonce = static_iv XOR seq (RFC 8446 §5.3) — the prerequisite the live
handshake driver needs before it can decrypt the server's flight.

- **Architect:** Add directional state to the ctx (key_out/iv_out, key_in/iv_in) +
  one installer `amni_tls_set_traffic_keys(ctx, send_secret, recv_secret)` that derives
  both via the already-RFC-verified Expand-Label ("key"→32 for ChaCha20, "iv"→12) and
  resets both sequence numbers. wrap uses the _out slot, unwrap the _in slot. Keep it
  role-agnostic: client installs (c_*, s_*), server installs (s_*, c_*).
- **Sentinel:** The nonce MUST be static_iv XOR left-padded-seq, not a bare seq — a
  constant nonce across records is catastrophic for a stream cipher. Test that record N
  fails to open at the wrong sequence (proves the nonce actually tracks seq). Fail-closed
  on auth is already covered by the AEAD.
- **Scholar:** RFC 8446 §5.3: nonce length = max(8, iv_len)=12; seq is left-padded to 12
  then XORed with the per-epoch write_iv; key/iv come from HKDF-Expand-Label(secret,"key"/
  "iv"). ChaCha20-Poly1305 key is 32 octets, iv 12. The IV derivation is cipher-independent
  (12 octets for both AES-GCM and ChaCha20) — so it can be checked byte-exact vs RFC 8448.
- **Engineer:** Anchor the new code to RFC 8448 values that are cipher-independent: iv from
  the server handshake secret = 5d313eb2671276ee13000b30 (already verified) and from the
  server app secret = cf782b88dd83549aadf1e984. Then a client/server pair (server recv =
  client send) round-trips a 3-record stream in order, and a fresh receiver fails to open
  record #2 first. The 32-byte ChaCha key is the same Expand-Label primitive at out_len=32;
  the round-trip + RFC-8439 AEAD cover its correct use (no AES-GCM-only RFC vector exists
  for it — noted honestly).
- **Pathfinder:** This turns the record layer from placeholder into real TLS 1.3 record
  protection. Next: the handshake state-machine driver (decrypt the flight, verify server
  Finished, switch to app keys) on top of this, then wire into the EFI fetch path. AES-GCM
  remains TODO, so a live fetch will offer ChaCha20-Poly1305 only.

**Verdict (5/5):** Add directional keying + real nonce + set_traffic_keys; verify IVs
byte-exact vs RFC 8448 (cipher-independent) + 3-record sequenced round-trip + reorder
rejection. Ship v2.38.0. Honest that the 32-byte key has no standalone RFC vector and that
wire-interop awaits the driver.
