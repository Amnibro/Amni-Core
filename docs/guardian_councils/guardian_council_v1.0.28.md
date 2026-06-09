# Guardian Council — v1.0.28 Hashing/MAC Libraries

## Tier Scope
Seven `_gw` shims for hashing/MAC library implementations: blake3, xxhash, cityhash, murmurhash, siphash, highwayhash, t1ha.

## Council

### Architect
Hash libraries share a "seed/key → update → finalize" interface with per-family tuning knobs. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- blake3: fan_cap (cap, fanout<=cap & non-zero) — `rejected_fanout`
- xxhash: seed_mask (allowlist bitmap, seed variants) — `rejected_seed`
- cityhash: bucket_min/bucket_max (range, bucket size) — `rejected_bucket_size`
- murmurhash: variant_pin (length equality, algorithm variant) — `rejected_variant`
- siphash: key_cap (cap, key length<=cap & non-zero) — `rejected_key_length`
- highwayhash: lane_mask (allowlist bitmap, SIMD lanes) — `rejected_lane`
- t1ha: bits_mask (allowlist bitmap, output bit width 32/64/128) — `rejected_bits`

### Scholar
All 7 prefixes and 7 `_gw`-suffixed filenames clean on axis. No pivots needed.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.29 Regex Engines — pcre_gw, re2_gw, hyperscan_gw, oniguruma_gw, tre_gw, sregex_gw, rure_gw.

## Decision
Majority approves: ship 7 modules, 0 pivots required.
