---
version: 1.0.40
tier: Static Analyzers
date: 2026-04-19
modules: semgrep_gw / sonarqube_gw / codeql_gw / infer_gw / coverity_gw / fortify_gw / snyk_code_gw
---

# Guardian Council — v1.0.40 Static Analyzers

## Architect
Static analysis tooling slots cleanly above v1.0.39 Code Formatters. Mix sentinel shapes: cap (semgrep, fortify, snyk_code), bitmap (codeql, infer), equality-pin (sonarqube, coverity). 5 cap/bitmap × 5 + 2 eq × 4 = 33.

## Sentinel
Prefix axis: smgg / snrg / cdqg / ifrg / cvtg / frtg / snkg. Verified 0 collisions in include/. snyk_code uses `snkg` (snyk-code-gw); reserve `snkg` namespace cleanly. No starlette/gitlab-style nearby clashes.

## Scholar
Static analyzers fit the validator family — they reject bad code. Sentinel-as-static-analyzer is conceptually aligned. autopep8/clippy precedent for severity/level pins.

## Engineer
Same proven shape as 7 prior tiers. 14 file Writes + 3 Edits + compile. Estimated +33 passes (7740 → 7773).

## Pathfinder
**v1.0.41 nomination: Code Coverage Tools** — gcov_gw, lcov_gw, jacoco_gw, istanbul_gw, coverage_py_gw, kcov_gw, llvm_cov_gw. Natural follow-on from analyzers (analyze → measure coverage).

**Decision**: 5–0 ship.
