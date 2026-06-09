# Guardian Council — Real ChaCha20-Poly1305 AEAD for TLS 1.3 (v2.1.5)

**Question:** The spec lists "Boot Security: AEAD currently placeholder". `amni_tls_wrap`/`unwrap` "encrypt" with `plain[i] ^ (seq^i)` and emit no tag — no confidentiality, no integrity. Replace it with a real AEAD without overreaching.

## Guardians

**Scholar** — Pick an AEAD with canonical, citable test vectors so correctness is provable, not asserted. RFC 8439 ChaCha20-Poly1305 has known-answer vectors for the ChaCha block (§2.4.2), Poly1305 MAC (§2.5.2), and the full AEAD (§2.8.2). Bit-exact match against those = correct. ✔ Vote: ChaCha20-Poly1305, verify against RFC 8439.

**Engineer** — ChaCha20-Poly1305 is ARX + Poly1305: no S-box tables, no GF(2^128) carry-less multiply, no data-dependent branches — ideal freestanding/kernel code. AES-GCM needs GHASH and is the riskier transcription. Implement the donna-32 Poly1305 (5×26-bit limbs, 64-bit products) — the reference everyone validates against. ✔ Vote: ChaCha20-Poly1305 first; AES-GCM later.

**Sentinel** — AEAD is worthless if `open` leaks on a forged tag. The tag compare MUST be constant-time, and decryption MUST NOT be exposed unless the tag verifies. Add a tamper test (flip one ciphertext/tag byte → `open` returns 0, no plaintext). Clamp Poly1305 `r`; never reuse (key,nonce). ✔ Vote: constant-time verify, fail-closed, tamper test mandatory.

**Architect** — Keep the AEAD a standalone module (`chacha20poly1305.c/.h`) with a clean seal/open API; `tls.c` consumes it. Wire it into the TLS 1.3 record layer per RFC 8446 §5.2: AAD = the 5-byte record header, the real content type rides as the last inner-plaintext byte, output = header‖ciphertext‖tag. Nonce = static IV XOR 64-bit seq (§5.3). ✔ Vote: standalone primitive, RFC 8446 record framing.

**Pathfinder** — Scope honestly. This delivers a *real, verified AEAD algorithm* and a *real authenticated record*. It does NOT deliver TLS key agreement — `hs_key` is still a placeholder traffic key until the HKDF-Expand-Label key schedule lands. That's the next crypto step. Don't claim a working TLS handshake. ✔ Vote: ship the AEAD + record protection; document the key-schedule gap.

## Decision (unanimous)
1. `chacha20poly1305.c/.h`: ChaCha20 block + keystream, Poly1305 (donna-32), `amni_aead_chacha20poly1305_seal/open` (RFC 8439 §2.8). Constant-time tag compare, fail-closed.
2. Rewrite `amni_tls_wrap`/`unwrap` to real AEAD record protection (RFC 8446 §5.2/§5.3): AAD = record header, content type in last inner byte, 16-byte tag.
3. Verify: `tests/test_chacha20poly1305.c` against RFC 8439 §2.5.2 + §2.8.2 vectors (bit-exact) + a tls.c roundtrip + a tamper-rejection assertion.
4. Update the 3 `test_kernel.c` TLS assertions (they pinned the placeholder format) and add the tamper check there too.
5. Honest changelog note: real AEAD + real record auth; traffic-key derivation (HKDF) still pending — `hs_key` is a placeholder key.
