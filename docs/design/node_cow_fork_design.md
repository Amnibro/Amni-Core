# Design — node-context COW fork (the Electron / Claude Desktop unlock)

## Why this is the gate
The north star (the maintainer, 2026-06-11) is running a browser, Claude Desktop (Electron = Node + Chromium), and Steam — all multi-process. Electron's main process `fork()`s/`spawn()`s many children that must run in ISOLATED address spaces while sharing the parent's pages copy-on-write. Amni-Core's cow2 fork (v3.112-144) copies a fixed 2MiB program window + 2MiB stack window EAGERLY per child. Node's address space is far larger than 2MiB, so eager full-copy is impossible and the 2MiB window doesn't cover node's real mappings. The unlock is FAULT-DRIVEN copy-on-write over node's WHOLE address space: mark the parent's pages read-only in the child's page tables, and on a write fault copy just that one page. v3.120's vfork-share attempt crashed precisely because it shared (not COW-copied) node's address space.

## What node's address space actually contains (to be COW'd)
- **The node ET_DYN image (~52MiB):** code + data, loaded by the ELF loader at `g_lx_win_vbase` (NOT via mmap). Mostly read-only code (shareable) + a smaller writable data/BSS region (needs COW).
- **V8's WebAssembly guard region (~10GiB, PROT_NONE, MAP_NORESERVE):** v3.106 found V8 reserves this; `efi_sys_mmap` caps `prot==0 && len>=4GiB` to 256MiB and returns the addr (V8 only touches a small committed slice). PROT_NONE pages never fault on write (never written) — no COW needed; just preserve the mapping in the child.
- **The JS heap + V8 zones (mmap, RW):** the bulk of mutable state — the primary COW target.
- **libuv thread stacks (mmap/clone, RW):** each worker thread's stack — COW per page.
- **The main guest stack window (2MiB, RW):** already COW'd by cow2 today.

So: code = share read-only; PROT_NONE guard = preserve; heap + stacks + data = fault-driven COW.

## The COW-fault primitive (what to build)
Amni-Core ALREADY has the two hard ingredients (discovered v3.156):
1. **A proven IDT framework** — `src/kernel/ksubstrate.c`: `amni_sub_make_idt_gate` builds gates; `build_our_idt` installs ISR stubs; `amni_sub_idt_probe` does `cli; sidt(save); lidt(new); int3; lidt(restore); sti` and catches the trap (verified: trap_count==1, vec==3). The same install/restore discipline extends to a **#PF gate (vector 14)**.
2. **A proven page-COW** — `amni_sub_cow_probe(vaddr,pp,cp)`: builds two page-table sets mapping `vaddr` to physical `pp` (parent) and `cp` (child), copies `pp→cp`, and verifies write-isolation across a CR3 switch (childsaw==parentafter==0xAAAAAAAA). This is EAGER COW; the fault handler makes it LAZY.

### The handler
A new `amni_sub_isr_pf` (vector 14 pushes an error code on the stack — the stub must `add $8,%rsp` before `iretq`). It calls a C dispatch that:
1. reads `CR2` (the faulting linear address),
2. walks the FAULTING task's page tables to the leaf entry for that page,
3. allocates a fresh physical frame, copies the original page into it (the "copy" of copy-on-write),
4. repoints the leaf entry at the new frame with `RW|P` (drop the read-only bit),
5. `invlpg` the address,
6. `iretq` → the faulting write instruction retries and now succeeds in the private copy.

### Prerequisites / gotchas
- **CR0.WP must be 1** for a supervisor (CPL 0) write to a read-only page to fault. UEFI may leave WP clear; the COW path must `mov %cr0` set bit 16 (WP) before running guest code and restore it after — gated, never on the normal boot path.
- **Page size:** cow_build today uses 2MiB huge pages (PS=1). Per-page COW at 2MiB granularity is coarse but simplest first; 4KiB COW (split the huge page) is the finer follow-on.
- **A page-frame allocator** is needed to hand out fresh frames for the copies (today the cow2 sets bump-allocate from a fixed BSS pool, cap 8). A real frame allocator over a large `efi_alloc` region lifts this.
- **Re-entrancy:** the handler runs on a fault; it must not itself fault. Pre-touch its working pages; keep it allocation-light (pre-reserve a frame pool).

## Staged, bootability-safe plan (each a gated probe, boot stays green)
1. **(this doc) Capture + analysis** — DONE (v3.156): the infra (IDT framework + page-COW) is identified; node's layout is enumerated above.
2. **#PF gate probe** — DONE (v3.157): `amni_sub_isr_pf` (vec-14 ISR, pops the CPU error code) installed via the proven IDT framework; CR0.WP set; a read-only test page write caught vector 14 with the right CR2. Verified trap_vec==14.
3. **COW-fault probe** — DONE (v3.157): `amni_sub_cowfault_probe` + `amni_sub_pf_dispatch` — the handler repoints the test page's PTE to a fresh frame + RW; the retried write lands in the copy; the original is unchanged. Marker `cowfault-17 vec=14`, six asserts (incl. original-unchanged). Gated behind ioctl 0x41570011; boot/node/cow2 untouched.
4. **Frame allocator** — DONE (v3.158): `amni_sub_cowfaultn_probe` + `amni_sub_pf_dispatch` mode 1 — a 2MiB-frame pool, bump-allocated on each fault; the handler walks CR2 to the PTE, copies the original page into a fresh frame, repoints. Verified: 3 distinct RO pages each get a private copy on demand (cowfaultn-17, n=3), originals unchanged. Gated behind ioctl 0x41570012.
5. **node-fork integration** — IN PROGRESS (v3.159 + v3.160): the per-region policy is proven on a node-shaped layout. v3.160 `amni_sub_noderegions_probe` builds a child set from a REGION LIST modeling node's address space — a large CODE region (5×2MiB, RO+shareable), a HEAP region (3×2MiB, RO→COW), and a not-present GUARD page (V8 PROT_NONE model) — runs the child under the #PF-COW handler, and verifies: the child reads all 5 code pages with ZERO copies (shared, PTE still == parent phys), writes 2 heap pages → 2 private copies (parent unchanged) + reads the 3rd (shared), and the guard is preserved verbatim → exactly 2 faults (only the heap writes). Marker `noderegions-17 node-layout-cow code=5shared heap=2cow guard=preserved n=2 vec=14 r=1`. Gated behind ioctl 0x41570014 (pool enlarged to 32MiB, g_pf_copy_base=8). REMAINING wiring: source node's ACTUAL region list from the live process (its real ET_DYN code extent, heap/mmap regions, the ~10GiB guard) and run its real fork child under this handler. **v3.161 SOURCING (the other half of step 5): the kernel now SNAPSHOTS node's REAL loaded layout** — node is ET_DYN (PIE), loaded via the identity allocator, so its layout lives in the loader's `amni_loaded_image_t` (load_base / memory_size / stack_base / stack_size), captured by `amni_efi_record_image` right after `amni_elf_load` for big images (file >= 1MiB), reported via gated ioctl 0x41570015. VERIFIED `noderealmap-17 node-real-layout-sourced regions=2 imgMB=50 stkKB=64 r=1` — the kernel read back node's genuine 50MiB image extent (the read-only code to SHARE) + its stack (to COW). REMAINING after this: enumerate node's mmap'd JS heap + the V8 PROT_NONE guard (a separate ET_DYN mmap path) + build a forked node child's page tables from this snapshot + run it under the #PF-COW handler. — earlier (v3.159): the SELECTIVE/LAZY COW policy is proven. `amni_sub_nodecow_probe` maps a contiguous 4-page (4×2MiB) parent region READ-ONLY in a child page-table set, runs the child under the #PF-COW handler, and the child writes 2 of 4 pages + reads the other 2 → exactly 2 faults, 2 private copies (parent unchanged), and the 2 UNTOUCHED pages stay SHARED (child PTE still == parent phys, child reads the parent's bytes through them). Marker `nodecow-17 lazy-cow-2of4-pages n=2 vec=14 r=1`. This is node-fork's policy in miniature: write→private, read→shared, copy on demand (only 2 of 4 faulted = on-demand, not eager). Gated behind ioctl 0x41570013. REMAINING wiring: feed node's ACTUAL region list into the same RO builder (52MiB ET_DYN code shareable, heap/libuv-stacks/data RO→COW, the V8 ~10GiB PROT_NONE guard preserved) + run a real forked node child under the handler; verify the child mutates its heap without touching the parent's.

## Risk discipline
Every step is a SEPARATE gated probe that installs/restores IDT + CR0 like the proven `amni_sub_idt_probe`, runs only when invoked, and never touches the normal boot / node / cow2 paths. A triple-fault in a probe is contained to that probe's marker; boot_smoke + node + qreg stay green throughout. This is the same incremental, revert-on-break discipline that carried v3.112→v3.155.
