# Guardian Council — v1.0.25 Protobuf/Serialization

## Tier Scope
Seven `_gw` shims for binary serialization format implementations: protobuf, flatbuffers, msgpack, cbor, avro, bson, ion.

## Council

### Architect
Serialization formats share an "encode → wire → decode" interface with schema/type tagging. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- protobuf: field_mask (allowlist bitmap, proto field tags) — `rejected_field`
- flatbuffers: offset_cap (cap, buffer offset<=cap & non-zero) — `rejected_offset`
- msgpack: type_mask (allowlist bitmap, msgpack type codes) — `rejected_msgpack_type`
- cbor: tag_pin (length equality, CBOR tag) — `rejected_tag`
- avro: schema_min/schema_max (range, schema id) — `rejected_schema_id`
- bson: doc_cap (cap, document depth<=cap & non-zero) — `rejected_document_depth`
- ion: annotation_mask (allowlist bitmap, Ion annotations) — `rejected_annotation`

### Scholar
Pivot rationale: `cbrg` would collide with cerberus_gw (v1.0.15) → cbor uses `cborg` to keep prefix unique. All other 6 prefixes and 7 `_gw`-suffixed filenames clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.26 Compression Libraries — zstd_gw, lz4_gw, snappy_gw, brotli_gw, zlib_gw, bzip2_gw, xz_gw.

## Decision
Majority approves: ship 7 modules with 1 prefix pivot (`cbrg`→`cborg`).
