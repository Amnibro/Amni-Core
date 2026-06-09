# Guardian Council — v1.0.19 Web Frameworks

## Tier Scope
Seven `_gw` shims for Python web frameworks: fastapi, flask, django, starlette, sanic, tornado, pyramid.

## Council

### Architect
Web frameworks share a "request → handler → response" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- fastapi: route_mask (allowlist bitmap, subset & non-zero) — `rejected_route`
- flask: bp_cap (cap, blueprint count<=cap & non-zero) — `rejected_blueprint_count`
- django: app_mask (allowlist bitmap, INSTALLED_APPS) — `rejected_app`
- starlette: mw_min/mw_max (range, middleware chain) — `rejected_middleware_count`
- sanic: worker_pin (length equality, worker fork count) — `rejected_worker_count`
- tornado: handler_mask (allowlist bitmap) — `rejected_handler`
- pyramid: view_cap (cap, view count<=cap & non-zero) — `rejected_view_count`

### Scholar
All seven prefixes (fapg, flkg, djng, stlg, sncg, trng, pyrg) clean. Zero collisions.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.20 ASGI/WSGI Servers — uvicorn_gw, gunicorn_gw, hypercorn_gw, daphne_gw, waitress_gw, bjoern_gw, meinheld_gw.

## Decision
Majority approves: ship 7 modules, no pivots needed.
