# Guardian Council — v1.0.21 GraphQL Servers

## Tier Scope
Seven `_gw` shims for GraphQL server implementations: graphene, strawberry, ariadne, tartiflette, hasura, apollo, mercurius.

## Council

### Architect
GraphQL servers share a "schema → query → resolver tree" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- graphene: type_mask (allowlist bitmap, registered types) — `rejected_type`
- strawberry: depth_cap (cap, query depth<=cap & non-zero) — `rejected_query_depth`
- ariadne: schema_pin (length equality, schema version) — `rejected_schema_version`
- tartiflette: directive_mask (allowlist bitmap, custom directives) — `rejected_directive`
- hasura: role_mask (allowlist bitmap, RBAC) — `rejected_role`
- apollo: batch_min/batch_max (range, federation batch size) — `rejected_batch_size`
- mercurius: sub_cap (cap, subscription count<=cap & non-zero) — `rejected_subscription_count`

### Scholar
Pivot rationale: `trtg` already owned by tensorrt_gw (amni_trtg_) → tartiflette uses `tartg`. Other prefixes derived from base initials and clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.22 WebSocket Stacks — websockets_gw, autobahn_gw, socketio_gw, channels_gw, swampyer_gw, wsproto_gw, simple_websocket_gw.

## Decision
Majority approves: ship 7 modules with prefix pivot for tartiflette.
