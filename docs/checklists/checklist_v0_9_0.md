# Checklist — v0.9.0 "Invariant Weave"
Scope: fill remaining subsystem gaps surfaced after v0.8.0. 9 modules, all API-stable + host-testable.

## Modules
- [x] `amni_core/atomics.h` — `__atomic_*` wrappers w/ volatile fallback (header-only)
- [x] `amni_core/heap.h` + `src/kernel/heap.c` — first-fit kmalloc/kfree + coalesce + magic guards
- [x] `amni_core/entropy.h` + `src/kernel/entropy.c` — TSC jitter → RNG feed
- [x] `amni_core/smp.h` + `src/kernel/smp.c` — CPU registry, per-CPU data, IPI send/broadcast
- [x] `amni_core/block.h` + `src/kernel/block.c` — block device registry, read/write/flush
- [x] `amni_core/vfs.h` + `src/kernel/vfs.c` — mount/open/read/write/close/stat + fs-op dispatch
- [x] `amni_core/shader.h` + `src/kernel/shader.c` — SHAKE-256 keyed shader cache, dispatch
- [x] `amni_core/uart.h` + `src/drivers/uart.c` — 16550-style ring buffer UART
- [x] `amni_core/kthread.h` + `src/kernel/kthread.c` — cooperative kthread scheduler

## Ceremony
- [x] Guardian council convened (`guardian_council_v0_9_0.md`)
- [x] Backups: Makefile, test_kernel.c, architecture-map.md, changelog.md → `.v0.8.0.bak`
- [x] Makefile: add 8 new `.c` files to CORE_SRCS (atomics is header-only)
- [x] Tests: `test_atomics/heap/entropy/smp/block/vfs/shader/uart/kthread` in `tests/test_kernel.c`
- [x] WSL gcc compile check: `gcc -O2 -Wall -Wextra -Iinclude -c <file>` per new module
- [x] `docs/architecture-map.md`: add v0.9.0 modules under §3.6, mark Phase 2 M7 start
- [x] `changelog.md`: v0.9.0 entry with all 9 modules
- [x] Rikku summary to user
