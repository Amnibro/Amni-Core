# Guardian Council — v1.0.15 Data Validation Libraries

## Tier Scope
Seven `_gw` shims for Python data-validation ecosystems: pydantic, marshmallow, cerberus, voluptuous, schema, jsonschema, attrs.

## Council

### Architect
Validation libs share a "schema → instance" interface. Each module exposes one validate-style entrypoint and one rejection counter scoped to the gate axis.

### Sentinel
Per-module gate axis:
- pydantic: model_mask (allowlist bitmap, subset & non-zero) — `rejected_model`
- marshmallow: field_mask (allowlist bitmap) — `rejected_field`
- cerberus: rules_pin (length equality) — `rejected_ruleset_len`
- voluptuous: required_mask (subset, all-required-present) — `rejected_required_keys`
- schema: type_min/type_max (range) — `rejected_type_code`
- jsonschema: draft_cap (cap, draft<=cap) — `rejected_draft`
- attrs: attr_cap (cap, count<=cap & non-zero) — `rejected_attr_count`

### Scholar
Pivot rationale: `pydg` already owned by pyaudio_gw (amni_pydg_) → pydantic uses `pdcg` (pydantic data check). Other prefixes derived from name initials and clean.

### Engineer
14 files (7 .h + 7 .c). Single-line bodies, ternary updates, fixed-size arrays, no heap. Append 7 entries to CORE_SRCS, 7 includes + 7 static test fns + 7 invocations to test_kernel.c.

### Pathfinder
Next tier nominee: v1.0.16 Configuration Libraries — hydra_gw, omegaconf_gw, dynaconf_gw, configparser_gw, toml_gw, yaml_gw, dotenv_gw.

## Decision
Majority approves: ship 7 modules with prefix pivot for pydantic.
