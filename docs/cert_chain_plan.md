# Cert chain-to-CA-root verification — plan + status

## Goal
Cryptographically verify the server cert chains to a trusted root CA (not just hostname + dates),
then fail-closed for named hosts -> a fully trusted authenticated API call from JS.

## DONE (v2.95.0)
- **Bignum RSA verify** (`src/kernel/rsa.c`): fixed-width bignum (RNL=128 limbs = up to 4096-bit, so
  4096-bit roots fit), left-to-right square-and-multiply modexp, bit-by-bit modular reduction.
  `amni_rsa_pkcs1_sha256_verify(n, e, sig, hash)` = s^e mod n then EMSA-PKCS1-v1.5 check vs the
  SHA-256 DigestInfo. HOST-TESTED bit-exact vs a real openssl RSA-2048 signature + tamper-reject
  (tests/test_rsa.c).
- **x509 extraction** (`src/kernel/x509.c`): `amni_x509_tbs` (the signed TBSCertificate),
  `amni_x509_signature` (signatureValue, unused-bits stripped), `amni_x509_rsa_pubkey` (modulus +
  exponent from subjectPublicKeyInfo).
- **Real cert chain-link verify** HOST-TESTED end-to-end (tests/test_certlink.c): parse a real
  openssl leaf (TBS+sig) + CA (RSA pubkey), SHA-256 the TBS, verify -> 1; tamper TBS -> 0.
- rsa.c compiled into the kernel (build_efi + Makefile) -- ready to wire.

## REMAINING (next rungs)
1. **ECDSA-P256-SHA256 verify** -- the LIVE hosts (Cloudflare, GitHub/Sectigo, Google/WE1) use ECDSA
   P-256 certs, not RSA. Needs NIST P-256 point math (Jacobian add/double, scalar mul) over the
   prime field + ECDSA verify (u1=H*s^-1, u2=r*s^-1, R=u1*G+u2*Q, check Rx==r mod n). Host-test vs a
   real ECDSA cert link. This is the gate to a LIVE "cert TRUSTED" against the real hosts.
2. **Full chain capture in TLS** -- amni_tls_client_handshake currently stores only the LEAF
   (ctx->server_cert). Capture ALL certs in the Certificate message (leaf + intermediates) so the
   chain can be walked.
3. **Embedded root trust store** -- embed a few well-known root CA pubkeys (ISRG Root X1 RSA-4096 for
   Let's Encrypt; common ECC roots). Walk leaf<-intermediate<-...<-root, verify each link's
   signature, and require the top to be a trusted (embedded) root.
4. **Wire into https_run_to** -- if the chain verifies to a trusted root AND hostname AND dates ->
   print "cert TRUSTED (chain verified)" + accept; else "chain UNVERIFIED". Fail-closed for named
   hosts once trust works. Live-verify vs example.com / a Let's Encrypt host.

## Note
Hostname + date fail-closed validation (v2.92) already provides meaningful protection. Full chain
trust is the "perfect" rung; the RSA core (v2.95) is the reusable foundation -- ECDSA reuses the
same x509 parsing with different sig math.
