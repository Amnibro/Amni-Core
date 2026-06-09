# Guardian Council — v1.0.17 CLI Frameworks

## Tier Scope
Seven `_gw` shims for Python CLI frameworks: click, typer, argparse, fire, docopt, plac, cement.

## Council

### Architect
CLI frameworks share a "raw argv → bound command" interface. Each module exposes one entrypoint scoped to a single gate axis.

### Sentinel
Per-module gate axis:
- click: cmd_mask (allowlist bitmap, subset & non-zero) — `rejected_command`
- typer: type_mask (allowlist bitmap) — `rejected_type`
- argparse: arg_cap (cap, count<=cap & non-zero) — `rejected_arg_count`
- fire: method_mask (allowlist bitmap) — `rejected_method`
- docopt: usage_min/usage_max (range) — `rejected_usage_len`
- plac: pos_pin (length equality) — `rejected_positional_count`
- cement: plugin_mask (allowlist bitmap) — `rejected_plugin`

### Scholar
Pivot rationale: `cmtg` already owned by comet_gw (amni_cmtg_) → cement uses `cemg`. Other prefixes derived from base initials and clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.18 HTTP Clients — requests_gw, httpx_gw, aiohttp_gw, urllib3_gw, treq_gw, niquests_gw, grequests_gw.

## Decision
Majority approves: ship 7 modules with prefix pivot for cement.
