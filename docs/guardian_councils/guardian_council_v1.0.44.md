---
version: 1.0.44
tier: Property Testing
date: 2026-04-19
modules: hypothesis_gw / quickcheck_gw / fast_check_gw / proptest_gw / jqwik_gw / scalacheck_gw / fscheck_gw
---

# Guardian Council — v1.0.44 Property Testing

## Architect
Property testing extends the test layer from example-based to invariant-based. Mix shapes: cap (hypothesis, quickcheck, jqwik), bitmap (fast_check, scalacheck), equality-pin (proptest, fscheck). 5 × 5 + 2 × 4 = 33.

## Sentinel
Prefix axis: **htsg** / qckg / fchg / ptsg / jqkg / **sckg** / fscg. **2 prefix pivots**: `hypg` collided with hyperscan_gw → pivoted hypothesis_gw to `htsg`; `sclg` collided with sycl_gw → pivoted scalacheck_gw to `sckg`. Verified clean.

## Scholar
Property testing is the natural conceptual successor to test frameworks + mocks — generalizing from concrete examples to universal properties. Sentinel-as-property-checker aligned.

## Engineer
Same proven pattern. 14 Writes + 3 Edits + compile. Estimated 7872 → 7905.

## Pathfinder
**v1.0.45 nomination: Fuzzers** — afl_gw, libfuzzer_gw, honggfuzz_gw, jazzer_gw, atheris_gw, syzkaller_gw, radamsa_gw. Natural follow-on (property tests → fuzzing).

**Decision**: 5–0 ship.
