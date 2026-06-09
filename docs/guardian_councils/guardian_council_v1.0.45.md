---
version: 1.0.45
tier: Fuzzers
date: 2026-04-19
modules: afl_gw / libfuzzer_gw / honggfuzz_gw / jazzer_gw / atheris_gw / syzkaller_gw / radamsa_gw
---

# Guardian Council — v1.0.45 Fuzzers

## Architect
Fuzzers extend property tests from generated samples to mutational coverage. Mix shapes: cap (afl, honggfuzz, atheris), bitmap (libfuzzer, syzkaller), equality-pin (jazzer, radamsa). 5 × 5 + 2 × 4 = 33.

## Sentinel
Prefix axis: aflg / lfzg / hgfg / jzrg / **atsg** / szkg / rdmg. **1 prefix double-pivot**: `athg` collided with auth0_gw → tried `atrg` (collided with attrs_gw) → settled on `atsg` (a-theri-s-gw). Verified clean.

## Scholar
Fuzzers hit the codebase from a different angle than property tests — random mutation rather than structured generation. The pairing covers complementary failure modes.

## Engineer
Same proven pattern. 14 Writes + 3 Edits + compile. Estimated 7905 → 7938.

## Pathfinder
**v1.0.46 nomination: Benchmarking Tools** — pytest_benchmark_gw, asv_gw, jmh_gw, criterion_gw, hyperfine_gw, sysbench_gw, wrk_gw. Natural follow-on (after correctness comes performance).

**Decision**: 5–0 ship.
