# Guardian Council — v1.0.30 Parser Generators Tier

**Date:** 2026-04-19
**Tier:** v1.0.30 Parser Generators
**Scope:** 7 `_gw` shim modules — yacc_gw, bison_gw, antlr_gw, lark_gw, tree_sitter_gw, pest_gw, peg_gw.

## Collision Scan
- Base filenames: clear (0 collisions).
- Prefixes `yccg`, `bisg`, `antg`, `lrkg`, `tsig`, `pstg`, `pegg`: all clear.
- 0 prefix pivots, 0 base pivots.

## Guardians

### Architect
Each generator gets a sentinel gate matching its native surface: grammar-version pin for yacc (POSIX vs extended), table-size cap for bison (LALR parse tables), target-language allowlist for antlr (java/py/cpp/etc.), algorithm pin for lark (LALR vs Earley), language allowlist for tree_sitter (registered grammars), rule-count cap for pest, recursion depth range for peg. Fixed-size; no heap.

### Sentinel
- yacc_gw (yccg): `grammar_version_pin` equality — `select(version)` rejects when ≠ pin (rejected_grammar).
- bison_gw (bisg): `table_size_cap` — `generate(table_size)` rejects when zero or above cap (rejected_table).
- antlr_gw (antg): `target_mask` bitmap — `emit(target)` rejects when zero or outside mask (rejected_target).
- lark_gw (lrkg): `algorithm_pin` equality — `parse(algorithm)` rejects when ≠ pin (rejected_algorithm).
- tree_sitter_gw (tsig): `language_mask` bitmap — `load(language)` rejects when zero or outside mask (rejected_language).
- pest_gw (pstg): `rule_count_cap` — `compile(rules)` rejects when zero or above cap (rejected_rules).
- peg_gw (pegg): `depth_min`/`depth_max` — `recurse(depth)` rejects when outside range (rejected_depth).

### Scholar
Sequence spans the parsing-algorithm spectrum: LALR (yacc/bison/lark-LALR), LL* (antlr), GLR (tree_sitter), PEG (pest, peg). Each gate maps to the documented limit most often encountered in production (table explosion, target codegen, recursion depth).

### Engineer
Uniform `amni_<prefix>_t` structs, typed `rejected_*` counters, single-op surface each: `select / generate / emit / parse / load / compile / recurse`. Zero comments, zero empty lines, ternary returns.

### Pathfinder
**Next tier proposal (v1.0.31):** Build Systems — make_gw, cmake_gw, meson_gw, bazel_gw, buck_gw, ninja_gw, scons_gw. Continues the toolchain progression after parsers.

## Vote
5/5 ratify. 0 pivots. Ship.
