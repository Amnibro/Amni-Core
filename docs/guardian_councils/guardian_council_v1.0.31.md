# Guardian Council — v1.0.31 Build Systems Tier

**Date:** 2026-04-19
**Tier:** v1.0.31 Build Systems
**Scope:** 7 `_gw` shim modules — gnumake_gw (base pivot from make_gw), cmake_gw, meson_gw, bazel_gw, buck_gw, ninja_gw, scons_gw.

## Collision Scan
- `make_gw.h` owned by v0.89.0 Chat Automation (Make.com / Integromat), prefix `mkg`. Pivot base → `gnumake_gw`, prefix `gmkg`.
- Other base filenames clear: `cmake_gw`, `meson_gw`, `bazel_gw`, `buck_gw`, `ninja_gw`, `scons_gw`. (Bare `bazel.h`, `cmake.h`, `meson.h`, `ninja.h` exist but differ by suffix.)
- Prefixes `cmkg`, `mesg`, `bzlg`, `bckg`, `nnjg`, `scng`, `gmkg`: all clear.
- 1 base pivot, 0 prefix pivots.

## Guardians

### Architect
Each build system gets a sentinel gate matching its native control surface: GNU Make target count cap, CMake generator pin (Unix Makefiles vs Ninja vs Visual Studio), Meson backend allowlist, Bazel toolchain allowlist, Buck rule-count cap, Ninja job concurrency cap, SCons env var count cap. Zero heap, fixed-size storage.

### Sentinel
- gnumake_gw (gmkg): `target_count_cap` — `build(targets)` rejects when zero or above cap (rejected_targets).
- cmake_gw (cmkg): `generator_pin` equality — `configure(generator)` rejects when ≠ pin (rejected_generator).
- meson_gw (mesg): `backend_mask` bitmap — `setup(backend)` rejects when zero or outside mask (rejected_backend).
- bazel_gw (bzlg): `toolchain_mask` bitmap — `register(toolchain)` rejects when zero or outside mask (rejected_toolchain).
- buck_gw (bckg): `rule_count_cap` — `query(rules)` rejects when zero or above cap (rejected_rules).
- ninja_gw (nnjg): `job_concurrency_cap` — `dispatch(jobs)` rejects when zero or above cap (rejected_jobs).
- scons_gw (scng): `env_var_count_cap` — `environment(env_vars)` rejects when zero or above cap (rejected_env_vars).

### Scholar
Base pivot `gnumake_gw` is library-faithful (GNU upstream name), avoiding confusion with Make.com chat automation. Gates map to real constraint points in each system's native vocabulary: CMake generators, Meson backends, Bazel toolchain registration, Ninja `-j` concurrency.

### Engineer
Uniform structs, typed `rejected_*` counters. Single-op surface each: `build / configure / setup / register / query / dispatch / environment`. Zero comments, zero empty lines, ternary returns.

### Pathfinder
**Next tier proposal (v1.0.32):** Package Managers (Language-Native) — npm_gw, pip_gw, cargo_gw, maven_gw, gradle_gw, composer_gw, gem_gw. Follows build systems with the per-language dependency story.

## Vote
5/5 ratify. 1 base pivot accepted. Ship.
