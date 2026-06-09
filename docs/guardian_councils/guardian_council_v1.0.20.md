# Guardian Council — v1.0.20 ASGI/WSGI Servers

## Tier Scope
Seven `_gw` shims for Python ASGI/WSGI server implementations: uvicorn, gunicorn, hypercorn, daphne, waitress, bjoern, meinheld.

## Council

### Architect
ASGI/WSGI servers share a "socket bind → worker pool → app delegate" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- uvicorn: loop_mask (allowlist bitmap, asyncio/uvloop) — `rejected_loop`
- gunicorn: worker_min/worker_max (range, fork count) — `rejected_worker_count`
- hypercorn: protocol_mask (allowlist bitmap, h11/h2/h3) — `rejected_protocol`
- daphne: channel_pin (length equality, layer version) — `rejected_channel_layer`
- waitress: thread_cap (cap, threads<=cap & non-zero) — `rejected_thread_count`
- bjoern: backlog_cap (cap, backlog<=cap & non-zero) — `rejected_backlog`
- meinheld: greenlet_mask (allowlist bitmap) — `rejected_greenlet`

### Scholar
All seven prefixes (uvcg, guncg, hpcng, dphg, wtsg, bjng, mhdg) clean. Zero collisions. Note: gunicorn uses `guncg` (5-letter) to avoid plausible future `gng` ambiguity.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.21 GraphQL Servers — graphene_gw, strawberry_gw, ariadne_gw, tartiflette_gw, hasura_gw, apollo_gw, mercurius_gw.

## Decision
Majority approves: ship 7 modules, no pivots needed.
