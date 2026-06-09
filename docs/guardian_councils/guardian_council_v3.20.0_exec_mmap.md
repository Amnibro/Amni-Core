# Guardian Council — v3.20.0 V8-JIT feasibility: executable mmap (Node arc rung 2)

**Task:** Determine whether the Linux personality can execute machine code written into an `mmap`'d page (V8's JIT requirement). Write programs/linuxjit.c (mmap RWX → write `mov eax,17; ret` → call → expect 17). Report honestly; this decides JIT vs `node --jitless`.

## Architect
Pure probe — no kernel change unless it fails. `efi_sys_mmap` allocates EfiLoaderData via allocate_pages; under UEFI boot services memory is identity-mapped with no NX, so allocated pages are typically executable. The probe confirms (or refutes) it empirically. **Approve.**

## Sentinel
Empirical, honest: the program literally writes machine code and calls it. Return 17 = exec works. If it faults/returns wrong, report it + the implication (need PROT_EXEC work or `node --jitless`). No faking. **Approve.**

## Scholar
6-arg mmap via sc6 (rdi/rsi/rdx/r10/r8/r9); prot=7 (R|W|X), flags=0x22 (MAP_PRIVATE|MAP_ANONYMOUS), fd=-1. Code bytes B8 11 00 00 00 C3 = `mov eax,17; ret`. Function-pointer call returns eax. **Approve.**

## Engineer
Raw-syscall ELF like linuxsock/linuxnet; build.sh + build_all.sh staging. boot_smoke must stay green; suite 5399/0. **Approve.**

## Pathfinder
If exec-from-mmap works for free (likely), it removes a major V8 blocker — Node can JIT, no jitless penalty. A key feasibility datapoint for the Node arc. **Approve.**

## Verdict
**5/5 APPROVE.** Probe exec-from-mmap via linuxjit (expect 17); report honestly + update node_plan.md rung 2; boot_smoke green.
