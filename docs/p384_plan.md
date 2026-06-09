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
DONE (v3.01.0): SHA-384 (sha512.c, host-tested vs FIPS KATs) + NIST P-384 ECDSA verify (ec_p384.c,
host-tested vs a real openssl sig) shipped + compiled into the kernel. x509 reports the curve
(coordlen 32/48) + ECDSA-SHA384 sigalg; certverify dispatches RSA-SHA256 / ECDSA-P256-SHA256 /
ECDSA-P384-SHA384. Embedded ISRG Root X2 + GTS Root R4. VERIFIED LIVE: jsonplaceholder + postman-echo
now verify TRUSTED (their P-384 chains), and an authenticated Bearer+JSON POST round-trips over the
postman-echo TRUSTED connection. Remaining UNVERIFIED live hosts (github=Sectigo, example.com=SSL.com)
just need their roots embedded -- data, not algorithm.
