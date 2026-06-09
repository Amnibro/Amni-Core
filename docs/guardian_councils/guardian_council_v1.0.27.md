# Guardian Council — v1.0.27 Cryptography Libraries

## Tier Scope
Seven `_gw` shims for cryptography library implementations: openssl, libsodium, mbedtls, wolfssl, bearssl, nacl, tink.

## Council

### Architect
Crypto libraries share a "cipher select → key/nonce → encrypt/sign" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- openssl: cipher_mask (allowlist bitmap, cipher suites) — `rejected_cipher`
- libsodium: nonce_cap (cap, nonce length<=cap & non-zero) — `rejected_nonce_length`
- mbedtls: curve_mask (allowlist bitmap, ECC curves) — `rejected_curve`
- wolfssl: suite_pin (length equality, cipher suite id) — `rejected_cipher_suite`
- bearssl: hash_min/hash_max (range, hash output length) — `rejected_hash_length`
- nacl: key_cap (cap, key length<=cap & non-zero) — `rejected_key_length`
- tink: keyset_mask (allowlist bitmap, keyset ids) — `rejected_keyset`

### Scholar
Pivot rationale: `mtlg` already owned by metal_gw (GPU compute) → mbedtls uses `mbtlg`. All other 6 prefixes and 7 `_gw`-suffixed filenames clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.28 Hashing/MAC Libraries — blake3_gw, xxhash_gw, cityhash_gw, murmurhash_gw, siphash_gw, highwayhash_gw, t1ha_gw.

## Decision
Majority approves: ship 7 modules with 1 prefix pivot (`mtlg`→`mbtlg`).
