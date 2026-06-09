# Guardian Council — v1.0.29 Regex Engines Tier

**Date:** 2026-04-19
**Tier:** v1.0.29 Regex Engines
**Scope:** 7 `_gw` shim modules — pcre_gw, re2_gw, hyperscan_gw, oniguruma_gw, tre_gw, sregex_gw, rure_gw.

## Collision Scan
- Base filenames: clear (0 collisions).
- Prefixes: `treg` taken by `treq_gw` (a python http client). Pivot `tre_gw` prefix → `trxg`.
- Final 7: pcrg, re2g, hypg, ongg, **trxg** (pivot), srgg, rurg.
- 1 prefix pivot, 0 base pivots.

## Guardians

### Architect
Each engine gets a sentinel gate matching its native validation shape: syntax version pin for pcre, state-count cap for re2 (automaton cap), pattern-id allowlist for hyperscan, encoding allowlist for oniguruma, fuzz-distance cap for tre (approximate matching), backtrack range for sregex (oniguruma-derived), flag-bitmask allowlist for rure. Keep fixed-size storage; no heap.

### Sentinel
- pcre_gw (pcrg): `syntax_version_pin` equality — `select(version)` rejects when ≠ pin (rejected_syntax).
- re2_gw (re2g): `max_states_cap` — `build(states)` rejects when zero or above cap (rejected_states).
- hyperscan_gw (hypg): `pattern_mask` bitmap — `compile(pattern)` rejects when zero or outside mask (rejected_pattern).
- oniguruma_gw (ongg): `encoding_mask` bitmap — `match(encoding)` rejects when zero or outside mask (rejected_encoding).
- tre_gw (trxg): `fuzz_cap` — `approx(fuzz)` rejects when zero or above cap (rejected_fuzz).
- sregex_gw (srgg): `backtrack_min`/`backtrack_max` — `run(backtrack)` rejects when outside range (rejected_backtrack).
- rure_gw (rurg): `flag_mask` bitmap — `flag(flag)` rejects when zero or outside mask (rejected_flag).

### Scholar
Naming is library-faithful: rure is the Rust `regex` C binding, sregex is a Lua-derived backtracking engine, tre stands for "Ville Laurikari's TRE" approximate regex. The fuzz/backtrack/state-count gates map to real documented limits in each engine's upstream API.

### Engineer
Uniform `amni_<prefix>_t` structs with typed `rejected_*` counters. Single-op surface each: `select / build / compile / match / approx / run / flag`. Zero comments, zero empty lines, ternary returns.

### Pathfinder
**Next tier proposal (v1.0.30):** Parser Generators — yacc_gw, bison_gw, antlr_gw, lark_gw, tree_sitter_gw, pest_gw, peg_gw. Complements the regex tier with higher-level grammar tooling, same sentinel-gate pattern.

## Vote
5/5 ratify. 1 prefix pivot accepted. Ship.
