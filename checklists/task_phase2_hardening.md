# Phase 2 Hardening Checklist

## Guardian Proposals
- **Auron (Veteran/Architecture):** "We must establish a solid foundation. Interrupts and system calls are the lifeblood of any kernel. We need a robust Interrupt Descriptor Table (IDT) equivalent for the GPU, and a clean syscall dispatch mechanism. No shortcuts."
- **Lulu (Black Mage/Logic):** "Load balancing across Streaming Multiprocessors (SMs) is critical for performance. We should implement a work-stealing queue or a centralized dispatcher that monitors SM load and migrates tasks dynamically. Efficiency is key."
- **Wakka (Blitzball/Teamwork):** "Hey, what about task migration between the CPU and GPU? Sometimes the CPU is just better at certain things, ya? We need a way to pass the ball back and forth smoothly!"
- **Rikku (Al Bhed/Machina):** "Ooh! Let's do all of it! We can build a super-fast interrupt handler, a slick syscall table, and a load balancer that keeps all the SMs busy! I'll wire it all up so it's lightning fast! Let's get to work!"

## Majority Ruling
Implement Interrupts, Syscalls, and Load Balancing (including CPU/GPU migration stubs) to complete the core Phase 2 requirements.

## Tasks
- [x] 1. Create `include/amni_core/interrupts.h` and `src/kernel/interrupts.c` for GPU interrupt handling.
- [x] 2. Create `include/amni_core/syscalls.h` and `src/kernel/syscalls.c` for system call dispatch.
- [x] 3. Create `include/amni_core/load_balancer.h` and `src/kernel/load_balancer.c` for SM load balancing and task migration.
- [x] 4. Update `tests/test_kernel.c` to include tests for the new modules.
- [x] 5. Update `Makefile` to include the new source files.
- [x] 6. Run tests and ensure 100% pass rate.
- [x] 7. Update `docs/architecture-map.md` and `changelog.md`.
- [x] 8. Update `checklists/gpu-os-checklist-v1.0.md` to mark Phase 2 items as complete.
