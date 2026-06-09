## Guardian Council — v1.0.34 Language Runtimes

**Slate**: cpython_gw / pypy_gw / node_runtime_gw / deno_gw / bun_gw / jvm_gw / dotnet_runtime_gw

### Architect
Map sentinel shapes to each runtime's signature constraint: GIL mode (cpython=eq), JIT trigger threshold (pypy=cap), worker pool size (node=cap), permission grants (deno=bitmap), heap budget (bun=cap), classpath count (jvm=cap), runtime version (dotnet=eq). Mixed cap/bitmap/eq for diversity.

### Sentinel
Reject zero in all gates; reject above cap; reject outside bitmap; reject mismatched pin. Typed counters: rejected_gil / rejected_jit / rejected_workers / rejected_permission / rejected_heap / rejected_classpath / rejected_version.

### Scholar
GIL mode is a discrete enum (0,1,2 for nogil/standard/free-threaded) → equality pin fits. JIT threshold and heap size are continuous quantities → caps. Permissions in deno are flag sets → bitmap. Classpath is count → cap. Runtime version (e.g., 6/8/9 for .NET) → equality pin.

### Engineer
4-letter prefixes: cpyg / pypg / ndrg / dnog / bung / jvmg / dnrg. All confirmed free against 1000+ existing prefixes. Filenames cpython_gw / pypy_gw / node_runtime_gw / deno_gw / bun_gw / jvm_gw / dotnet_runtime_gw distinct from bunny_gw / jvm / nodejs_rt / dotnet_rt.

### Pathfinder
v1.0.35 nomination: **WebAssembly Runtimes** — wasmtime_gw, wasmer_gw, wasm3_gw, wavm_gw, wabt_gw, wamr_gw, lucet_gw. Continues runtime-layer ladder from native to portable bytecode.

**Vote**: Architect / Sentinel / Scholar / Engineer / Pathfinder all approve. Unanimous, ship.
