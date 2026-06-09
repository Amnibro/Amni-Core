# Guardian Council — v1.0.18 HTTP Clients

## Tier Scope
Seven `_gw` shims for Python HTTP client libraries: requests, httpx, aiohttp, urllib3, treq, niquests, grequests.

## Council

### Architect
HTTP clients share a "method/url → response" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- requests: method_mask (allowlist bitmap, subset & non-zero) — `rejected_method`
- httpx: timeout_cap (cap, timeout<=cap & non-zero) — `rejected_timeout`
- aiohttp: conn_min/conn_max (range, pool size) — `rejected_conn_pool`
- urllib3: retry_cap (cap, retries<=cap, zero allowed) — `rejected_retries`
- treq: scheme_mask (allowlist bitmap, http/https) — `rejected_scheme`
- niquests: http_pin (length equality, HTTP version pin) — `rejected_http_version`
- grequests: batch_cap (cap, count<=cap & non-zero) — `rejected_batch_size`

### Scholar
All seven prefixes (rqsg, hpxg, aiog, urlg, treg, niqg, grqg) clean. Zero collisions.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.19 Web Frameworks — fastapi_gw, flask_gw, django_gw, starlette_gw, sanic_gw, tornado_gw, pyramid_gw.

## Decision
Majority approves: ship 7 modules, no pivots needed.
