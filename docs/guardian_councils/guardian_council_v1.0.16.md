# Guardian Council — v1.0.16 Configuration Libraries

## Tier Scope
Seven `_gw` shims for Python configuration ecosystems: hydra, omegaconf, dynaconf, configparser, toml, yaml, dotenv.

## Council

### Architect
Configuration libs share a "source → resolved tree" interface. Each module exposes one resolve-style entrypoint and one rejection counter scoped to the gate axis.

### Sentinel
Per-module gate axis:
- hydra: group_mask (allowlist bitmap, subset & non-zero) — `rejected_group`
- omegaconf: depth_cap (cap, depth<=cap & non-zero) — `rejected_depth`
- dynaconf: env_mask (allowlist bitmap) — `rejected_env`
- configparser: section_cap (cap, count<=cap & non-zero) — `rejected_section_count`
- toml: spec_min/spec_max (range) — `rejected_spec`
- yaml: doc_pin (length equality) — `rejected_doc_count`
- dotenv: var_mask (allowlist bitmap) — `rejected_var`

### Scholar
Prefixes derived from base initials. All seven prefixes (hydg, omcg, dycg, cpsg, tmlg, ymlg, dvng) clean. Zero collisions.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.17 CLI Frameworks — click_gw, typer_gw, argparse_gw, fire_gw, docopt_gw, plac_gw, cement_gw.

## Decision
Majority approves: ship 7 modules, no pivots needed.
