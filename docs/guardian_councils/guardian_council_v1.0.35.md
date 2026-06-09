## Guardian Council — v1.0.35 WebAssembly Runtimes

**Slate**: wasmtime_gw / wasmer_gw / wasm3_gw / wavm_gw / wabt_gw / wamr_gw / lucet_gw

### Architect
Wasm runtimes vary by execution strategy: wasmtime/lucet (AOT JIT), wasmer (multi-engine), wasm3 (interpreter), wavm (LLVM JIT), wabt (toolkit), wamr (micro). Map sentinel to each runtime's signature constraint: instance count cap, engine pin, stack size cap, JIT tier pin, tool bitmap, mode bitmap, module count cap.

### Sentinel
Reject zero in all gates; reject above cap; reject outside bitmap; reject mismatched pin. Typed counters: rejected_instances / rejected_engine / rejected_stack / rejected_tier / rejected_tool / rejected_mode / rejected_modules.

### Scholar
Wasmer engines are discrete enums (cranelift/llvm/singlepass) → equality. WAVM JIT tier (O0/O1/O2) → equality. WABT tools (wat2wasm, wasm2wat, wasm-objdump, wasm-validate) → bitmap. WAMR modes (interp/aot/jit/fast-jit) → bitmap. Wasmtime instances, wasm3 stack, lucet modules → continuous caps.

### Engineer
4-letter prefixes: wstg / wsmg / ws3g / wvmg / wbtg / wmrg / lctg. All confirmed free against 1000+ existing prefixes. Filenames distinct — no existing wasm-related modules in include/amni_core/.

### Pathfinder
v1.0.36 nomination: **Container Orchestrators** — kubernetes_gw, nomad_gw, swarm_gw, mesos_gw, openshift_gw, rancher_gw, eks_gw. Continues platform-runtime ladder from native → wasm → orchestration.

**Vote**: Architect / Sentinel / Scholar / Engineer / Pathfinder all approve. Unanimous, ship.
