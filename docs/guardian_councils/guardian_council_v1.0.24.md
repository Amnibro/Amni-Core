# Guardian Council — v1.0.24 gRPC/RPC Stacks

## Tier Scope
Seven `_gw` shims for gRPC/RPC stack implementations: grpcpp (pivoted from grpc), grpcio, grpc_web, twirp, thrift, capnproto, jsonrpc.

## Council

### Architect
RPC stacks share a "service registry → method dispatch → wire framing" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- grpcpp: deadline_cap (cap, deadline_ms<=cap & non-zero) — `rejected_deadline`
- grpcio: stream_cap (cap, concurrent streams<=cap & non-zero) — `rejected_stream_count`
- grpc_web: cors_mask (allowlist bitmap, allowed origins) — `rejected_origin`
- twirp: service_mask (allowlist bitmap, RPC services) — `rejected_service`
- thrift: proto_pin (length equality, protocol version) — `rejected_protocol_version`
- capnproto: seg_min/seg_max (range, segment size) — `rejected_segment_size`
- jsonrpc: method_mask (allowlist bitmap, RPC methods) — `rejected_method`

### Scholar
Base pivot: `grpc_gw.h` already exists (amni_grpcgw_) from prior tier → nominated `grpc` base pivoted to `grpcpp` (real C++ gRPC library). Prefix `grppg`. All other 6 `_gw`-suffixed filenames clean. All 7 prefixes clean on axis.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.25 Protobuf/Serialization — protobuf_gw, flatbuffers_gw, msgpack_gw, cbor_gw, avro_gw, bson_gw, ion_gw.

## Decision
Majority approves: ship 7 modules with 1 base pivot (grpc_gw→grpcpp_gw).
