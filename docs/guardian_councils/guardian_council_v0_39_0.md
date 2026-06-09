# Guardian Council — v0.39.0 "Build"

**Convened:** 2026-04-19
**Scope:** Add 7 build/toolchain daemon modules: cmake, ninja, gcc_tc, llvm_tc, autotools, meson, bazel
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "cmake|ninja|gcc_tc|llvm_tc|autotools|meson|bazel"
→ 0 collisions (301 headers total)
```

## Proposals

### Architect — BUILD
v0.38.0 Runtime established language VMs; v0.39.0 Build is how those VMs' apps get constructed. Natural Mint-parity tier: `cmake`, `ninja`, `gcc`, `clang/llvm`, `autotools`, `meson`, `bazel` all ship on Linux Mint.

### Sentinel — BUILD
autotools gives us a **phase state machine** (configure → make → install) — reject out-of-order phase with rejected_bad_phase. cmake/meson enforce setup-before-build. Each toolchain daemon gets the usual typed rejections.

### Scholar — BUILD
These daemons manage project/target/artifact tables in-memory like their Unix equivalents manage build trees on disk. The toolchain daemons (gcc_tc, llvm_tc) model translation-unit → object lifecycles matching actual multi-phase pipelines.

### Engineer — BUILD
Same shape, fixed-array daemons. Expect ~95-110 T() assertions. Projection: 3642 + ~100 ≈ **3745 passes / 0 fails**.

### Pathfinder — BUILD
After v0.39.0 Build, v0.40.0 candidates: data-pipeline tier (airflow, spark, flink, hadoop) or CI tier (jenkins, gitlab_ci, buildbot, drone, tekton, argo, circle). Build-tier first because it's the direct consumer of the runtime tier.

## Module manifest
- **cmake.c/h** — 16 projects × 32 targets. configure → generate → build.
- **ninja.c/h** — 32 targets + edges. add_target; build_target; clean.
- **gcc_tc.c/h** — 16 TUs × 16 objects. compile(tu) → obj_id; link → exe.
- **llvm_tc.c/h** — 16 TUs × 16 IR + 16 objects. emit_ir; optimize; codegen.
- **autotools.c/h** — 8 packages × phase {CONFIGURED, MADE, INSTALLED}. strict phase gate.
- **meson.c/h** — 16 projects × 32 targets. setup → compile → install; setup-gate.
- **bazel.c/h** — 8 workspaces × 32 rules × 16 artifacts. build_rule returns artifact id.

## Target
3642 → ~3745 passes / 0 fails.
