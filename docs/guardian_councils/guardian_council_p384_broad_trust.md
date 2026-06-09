# Guardian Council — v3.01.0: ECDSA-P384 + SHA-384 -> broad trusted HTTPS + trusted auth POST

v3.00 found broad public trust gated on ECDSA-P384. This turn adds it (+ SHA-384) so modern public
chains verify TRUSTED -- and the authenticated POST now rides a chain-verified connection.

## Question
Can we add NIST P-384 + SHA-384 bit-exact and broaden trusted HTTPS to the modern ECDSA-P384 hosts?

## Guardians

- **Architect** — SHA-384 = SHA-512 core (64-bit words, 80 rounds) with the SHA-384 IV, truncated to
  48 bytes (sha512.c). P-384 ECDSA verify = ec_p256.c structure with 12-limb fields + P-384
  constants (ec_p384.c). certverify dispatches RSA-SHA256 / ECDSA-P256-SHA256 / ECDSA-P384-SHA384 by
  (amni_x509_sigalg, issuer curve from amni_x509_ec_pubkey coordlen). VOTE: add both, parameterize.

- **Sentinel** — BIT-EXACT: host-test SHA-384 vs the FIPS "abc"+empty KATs; host-test P-384 verify
  vs a REAL openssl secp384r1/SHA-384 sig + tamper/wrong-key. Keep all prior tests green. VOTE:
  vectors-first.

- **Scholar** — broaden by embedding the modern ECDSA roots (ISRG Root X2, GTS Root R4) + keep RSA
  roots. Report which live hosts now verify TRUSTED. HONEST: hosts whose root we still don't embed
  (Sectigo/SSL.com) stay UNVERIFIED -- pure data. VOTE: embed + report.

- **Engineer** — x509: amni_x509_ec_pubkey reports coordlen (32=P-256 / 48=P-384); amni_x509_ecdsa_sig
  pads r,s to coordlen; amni_x509_sigalg += ECDSA-SHA384 (OID ...4.3.3). sha512.c + ec_p384.c into the
  kernel + Makefile + every test linking certverify. VOTE: ship + verify live.

- **Pathfinder** — with P-384, the authenticated JSON POST now rides a CHAIN-VERIFIED TRUSTED
  connection to a real public API (postman-echo) -> the complete telemetry shape: trusted TLS + auth
  header + JSON body + JSON response. VOTE: land it.

## Decision (5/5)
Add SHA-384 (sha512.c) + P-384 ECDSA (ec_p384.c), host-test both bit-exact; dispatch by sigalg+curve
in certverify; embed ISRG X2 + GTS R4. VERIFIED LIVE: jsonplaceholder + postman-echo verify TRUSTED
(P-384 chains), and the Bearer+JSON POST to postman-echo round-trips over the TRUSTED connection.
github/example.com stay UNVERIFIED (roots not embedded = data). Creed: v3.01.0 (no 6), guardian not
daemon, prime in spirit, light over evil.
