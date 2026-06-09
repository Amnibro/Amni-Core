# Guardian Council — v1.0.32 Package Managers Tier

**Date:** 2026-04-19
**Tier:** v1.0.32 Package Managers (Language-Native)
**Scope:** 7 `_gw` shim modules — npm_gw, pip_gw, cargo_gw, maven_gw, gradle_gw, composer_gw, gem_gw.

## Collision Scan
- Base filenames: clear (0 collisions; `pipedream_gw`, `piper_tts_gw` etc. differ past `pip` prefix).
- Prefix `cpsg` owned by `configparser_gw`. `cmpg` (composer) is clear — no pivot needed.
- Final prefixes: npmg, pipg, crgg, mvng, grdg, cmpg, gemg — all clear.
- 0 collisions, 0 pivots.

## Guardians

### Architect
Each manager gets a sentinel gate matching its native surface: npm registry pin, pip index URL allowlist, cargo features cap, maven scope allowlist (compile/runtime/test/provided), gradle task count cap, composer stability pin (dev/alpha/beta/stable), gem source allowlist. Fixed-size; no heap.

### Sentinel
- npm_gw (npmg): `registry_pin` equality — `resolve(registry)` rejects when ≠ pin (rejected_registry).
- pip_gw (pipg): `index_url_mask` bitmap — `install(index_url)` rejects when zero or outside mask (rejected_index).
- cargo_gw (crgg): `features_cap` — `build(features)` rejects when zero or above cap (rejected_features).
- maven_gw (mvng): `scope_mask` bitmap — `dependency(scope)` rejects when zero or outside mask (rejected_scope).
- gradle_gw (grdg): `task_count_cap` — `run(tasks)` rejects when zero or above cap (rejected_tasks).
- composer_gw (cmpg): `stability_pin` equality — `require(stability)` rejects when ≠ pin (rejected_stability).
- gem_gw (gemg): `source_mask` bitmap — `install(source)` rejects when zero or outside mask (rejected_source).

### Scholar
Gates mirror what each upstream tool actually checks: npm's `publishConfig.registry`, pip's `--index-url`, cargo's `[features]`, maven's `<scope>`, gradle's `--parallel --max-workers`, composer's `minimum-stability`, gem's `--source`. Library-faithful vocabulary.

### Engineer
Uniform structs, typed `rejected_*` counters. Single-op surface each: `resolve / install / build / dependency / run / require / install`. Zero comments, zero empty lines, ternary returns.

### Pathfinder
**Next tier proposal (v1.0.33):** System Package Managers — apt_gw, yum_gw, dnf_gw, pacman_gw, apk_gw, portage_gw, zypper_gw. Follows language-native managers with OS-level dependency story.

## Vote
5/5 ratify. 0 pivots. Ship.
