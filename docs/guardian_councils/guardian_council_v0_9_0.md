---
task: v0.9.0 — atomics, heap, entropy, smp, block, vfs, shader, uart, kthread
date: 2026-04-17
---

# Guardian Council — v0.9.0

## Architect
Each layer gets a clean boundary: atomics under everything, heap under dispatchers, block under vfs, vfs under applications. No upward dependencies.

## Sentinel
Heap must detect double-free. Block read must zero the buffer on failure. VFS open must reject path traversal (`..`). SMP ipi_send must no-op safely when only 1 CPU is up.

## Scholar
atomics: GCC `__atomic_*` intrinsics — portable across clang/gcc/MSVC. Heap: first-fit free-list with coalescing is textbook enough to trust; skip slab for v1. Block: sector size = 4096 (NVMe native).

## Engineer
Keep everything host-side testable. atomics: fall back to volatile when builtins absent. Entropy: TSC via `__rdtsc()` on x86, clock_gettime on POSIX, EFI RT GetTime on EFI. SMP: topology parsed from ACPI MADT (already scaffolded in `acpi.c`).

## Pathfinder
Nine modules is the right size. More would drift into speculation; fewer leaves obvious holes. Ship.

## Vote
Unanimous: ship all 9 with Sentinel's safety invariants enforced in tests.
