# ECDSA-P384 verify — plan (next rung for broad public chain-trust)

## Why
v3.00.0 found that broader public chain-TRUST is gated on ECDSA-P384, not data:
- Let's Encrypt E-series intermediates (E1/E5/E8) are ECDSA **P-384**.
- Google Trust Services (WE1) chains via **GTS Root R4** = ECDSA **P-384**.
- example.com (Cloudflare) chains to SSL.com ECC roots (un-embedded; some P-384).

Our `ec_p256.c` does NIST **P-256 only**, and `rsa.c` does RSA (any size). So chains that are
all-RSA (e.g. valid-isrgrootx1.letsencrypt.org -> ISRG Root X1) verify TRUSTED, but any link signed
with ECDSA-P384 makes the chain show "chain UNVERIFIED" even when the right root is embedded.

## Plan
1. Generalize the EC code (or add `ec_p384.c`): NIST P-384 prime field (p = 2^384 - 2^128 - 2^96 +
   2^32 - 1), 12x32 limbs, Jacobian point math (a=-3), scalar mul, ECDSA verify with SHA-384 (P-384
   sigs are typically `ecdsa-with-SHA384`, OID 1.2.840.10045.4.3.3) -- so also need SHA-384 (extend
   crypto.c, currently SHA-256 only).
2. `amni_x509_sigalg` -> add ECDSA-SHA384 (and RSA cases as-is); the chain walk picks the curve+hash.
3. `amni_x509_ec_pubkey` -> handle P-384 points (97-byte 04||X(48)||Y(48)); needs to know the curve
   (from the SPKI algorithm params OID: prime256v1 1.2.840.10045.3.1.7 vs secp384r1 1.3.132.0.34).
4. Host-test vs a real openssl P-384 sig + a real ECDSA-P384 cert link.
5. Embed GTS Root R4 (ECDSA P-384) + the LE E-root, re-run -> jsonplaceholder/postman-echo/LE-ECDSA
   verify TRUSTED.

## Status
SCOPED. v3.00.0 shipped: RSA + ECDSA-P256 chain-link verify (covers all-RSA + P-256 chains) +
authenticated POST. P-384 (+ SHA-384) is the dedicated next rung for full modern-chain coverage.
