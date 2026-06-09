# Checklist — Real ChaCha20-Poly1305 AEAD for TLS 1.3 (v2.1.5) — COMPLETE

- [x] Backup tls.c, tls.h, test_kernel.c → backups/*.v2.1.4.bak
- [x] include/amni_core/chacha20poly1305.h — API + AMNI_AEAD_TAG_LEN
- [x] src/kernel/chacha20poly1305.c — ChaCha20 (§2.3) + Poly1305 donna-32 (§2.5) + AEAD seal/open (§2.8), constant-time fail-closed open
- [x] tests/test_chacha20poly1305.c — RFC 8439 §2.5.2 + §2.8.2 KATs + tamper-reject — 6/6 PASS (bit-exact)
- [x] tls.c: amni_tls_wrap/unwrap real AEAD (AAD=header, content-type last inner byte, 16B tag, nonce=IV^seq)
- [x] tests/test_tls_aead.c — roundtrip + ciphertext≠plaintext + tamper-reject — PASS
- [x] Update test_kernel.c TLS assertions to new record format + add tamper assertion (syntax-checked clean)
- [x] Add chacha20poly1305.c to Makefile CORE_SRCS
- [x] EFI image unaffected (tls.c not in efi:) — build_efi.sh green (438784 B)
- [x] All v2.1.4 exec tests still PASS (macho/elf/pe)
- [x] changelog.md v2.1.5 + architecture-map.md header
- [ ] FUTURE: HKDF-Expand-Label key schedule → real traffic keys (hs_key is placeholder); AES-GCM suite; link TLS into the boot network stack
