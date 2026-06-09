---
version: 1.0.41
tier: Code Coverage Tools
date: 2026-04-19
modules: gcov_gw / lcov_gw / jacoco_gw / istanbul_gw / coverage_py_gw / kcov_gw / llvm_cov_gw
---

# Guardian Council — v1.0.41 Code Coverage Tools

## Architect
Code coverage follows static analyzers naturally — analyze then measure. Mix shapes: cap (gcov, lcov, coverage_py), bitmap (istanbul, kcov), equality-pin (jacoco, llvm_cov). 5 × 5 + 2 × 4 = 33.

## Sentinel
Prefix axis: gcvg / lcvg / jccg / istg / cvyg / kcvg / llcg. Verified 0 collisions. coverage_py uses `cvyg` (coverage-py-gw) to dodge prior `cvtg` (coverity). llvm_cov uses `llcg` to dodge `lcvg` (lcov).

## Scholar
Coverage tools are validators of validators — they measure how thoroughly code was tested. Sentinel-as-coverage-meter pattern aligned.

## Engineer
Same proven pattern. 14 Writes + 3 Edits + compile. Estimated 7773 → 7806.

## Pathfinder
**v1.0.42 nomination: Test Frameworks** — pytest_gw, unittest_gw, mocha_gw, jest_gw, junit_gw, rspec_gw, gtest_gw. Natural follow-on (run tests → measure coverage → analyze → format → lint).

**Decision**: 5–0 ship.
