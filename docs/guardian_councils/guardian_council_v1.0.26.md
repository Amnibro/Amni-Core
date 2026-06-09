# Guardian Council — v1.0.26 Compression Libraries

## Tier Scope
Seven `_gw` shims for compression library implementations: zstd, lz4, snappy, brotli, zlib, bzip2, xz.

## Council

### Architect
Compression libraries share a "level/quality → block → stream" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- zstd: level_min/level_max (range, compression level 1-22) — `rejected_level`
- lz4: block_cap (cap, block size<=cap & non-zero) — `rejected_block_size`
- snappy: framed_pin (length equality, framing magic) — `rejected_framing`
- brotli: quality_cap (cap, quality 1-11 & non-zero) — `rejected_quality`
- zlib: window_mask (allowlist bitmap, window bits 8-15) — `rejected_window_bits`
- bzip2: workfactor_cap (cap, work factor & non-zero) — `rejected_work_factor`
- xz: preset_mask (allowlist bitmap, xz presets 0-9) — `rejected_preset`

### Scholar
Pivot rationale: `snpg` already owned by snowplow_gw → snappy uses `snapg`. All other 6 prefixes and 7 `_gw`-suffixed filenames clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.27 Cryptography Libraries — openssl_gw, libsodium_gw, mbedtls_gw, wolfssl_gw, bearssl_gw, nacl_gw, tink_gw.

## Decision
Majority approves: ship 7 modules with 1 prefix pivot (`snpg`→`snapg`).
