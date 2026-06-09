# Guardian Council — v0.38.0 "Runtime"

**Convened:** 2026-04-19
**Scope:** Add 7 language runtime daemon modules: jvm, python_rt, nodejs_rt, ruby_rt, php_fpm, dotnet_rt, go_rt
**Decision:** 5-0 **BUILD**

---

## Pre-check
```
ls include/amni_core/ | grep -iE "jvm|python_rt|nodejs_rt|ruby_rt|php_fpm|dotnet_rt|go_rt"
→ 0 collisions (294 headers total)
```

## Proposals

### Architect — BUILD
v0.37.0 "Watch" established ops/observability. Runtime tier is the next concentric ring — the language VMs/interpreters that user apps run on. Fixed-array daemons modeling loaded modules/classes + running instances per runtime is idiomatic for Amni-Core.

### Sentinel — BUILD
Each runtime gets typed rejections: dup class/module, unknown instance, runtime-not-started, version-mismatch. Sealed/init guards where applicable (jvm requires class loaded before instantiate; php_fpm requires pool open before request).

### Scholar — BUILD
Linux Mint daemon parity: `java`, `python3`, `node`, `ruby`, `php-fpm`, `dotnet`, `go` are all first-class on Mint. All seven plug into package registries (postgres/redis/rabbitmq already landed in v0.35/36) and containers (docker/containerd in v0.37).

### Engineer — BUILD
Same shape as prior ticks: fixed-size arrays, 1-based ids, typed rejection counters, ternary-heavy. Expect ~90-110 T() assertions. Projection: 3538 + ~100 ≈ **3640 passes / 0 fails**.

### Pathfinder — BUILD
After v0.38.0 Runtime, v0.39.0 candidates: build tier (cmake/ninja/gcc/llvm_tc), or data-pipeline tier (airflow/spark/flink/hadoop). Runtime now because it directly consumes the storage/queue substrate.

## Module manifest
- **jvm.c/h** — 16 classes + 16 objects. load_class → class_idx; instantiate → obj_id; invoke; unload.
- **python_rt.c/h** — 16 modules + 16 interpreters. import_mod; start_interp → id; exec; stop.
- **nodejs_rt.c/h** — 16 modules + 16 workers. require → mod_idx; spawn_worker → id; terminate.
- **ruby_rt.c/h** — 16 gems + 16 fibers. load_gem; spawn_fiber → id; resume; terminate.
- **php_fpm.c/h** — 8 pools + 16 workers. pool_open; spawn; request → count; pool_close.
- **dotnet_rt.c/h** — 16 assemblies + 16 domains. load_asm; create_domain → id; unload_domain.
- **go_rt.c/h** — 16 packages + 32 goroutines. register_pkg; spawn_goroutine → id; done; gc_cycle.

## Target
3538 → ~3640 passes / 0 fails.
