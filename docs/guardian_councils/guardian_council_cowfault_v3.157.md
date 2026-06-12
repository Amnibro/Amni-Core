# Guardian Council — v3.157.0: a working #PF-driven copy-on-write page (the Electron-unlock primitive)

**Question:** Execute the FIRST gated probe of the node-COW-fork design (the Electron unlock): a #PF handler that catches a write fault on a read-only page and does copy-on-write — repoint the PTE to a fresh copy, retry, original unchanged. Verified, gated, boot stays green.

## Architect
This is THE hard kernel piece node-fork needs: fault-driven, lazy, per-page COW. The proven `amni_sub_idt_probe` (install/restore IDT around a trap) and `amni_sub_map_window_probe` (build page tables, CR3-switch, fault-test, restore) are the exact templates. New: a vector-14 (#PF) ISR + CR0.WP so a supervisor write to a read-only page faults, and a handler that performs the copy. **Vote: a gated cowfault probe built on the two proven templates.**

## Sentinel
A live #PF handler + CR3 switch + CR0.WP carries real triple-fault risk — but it is GATED behind a new ioctl (0x41570011) called only by the `cowfault` test program; it never runs on boot / node / cow2. The probe saves and restores IDT, CR3, and CR0 exactly like `amni_sub_idt_probe`. If it crashed, only the cowfault probe would fail; everything else stays green. Backed up ksubstrate.c + efi_syscalls.c. **Vote: yes; fully gated, save/restore discipline, broad re-verify.**

## Scholar
The verification is end-to-end and strict: `trap_count==1` (exactly one fault), `trap_vec==14` (a real #PF, confirmed in the marker as vec=14), `handled==1` (the handler ran), the retried write returned the sentinel (`rb`), the COPY received the write (`cp[0]==sentinel`), the copy preserved the original data (`cp[8]==0x17…`), AND the ORIGINAL page is unchanged (`pp[0]==0`) — that last check is the definition of copy-on-write isolation. A stub couldn't pass all six. **Vote: yes; this is genuine COW, not a no-op.**

## Engineer
ksubstrate.c: `amni_sub_isr_pf` (vector-14 stub; pops the CPU-pushed error code with `add $8,%rsp` before `iretq`) + `amni_sub_pf_dispatch` (reads CR2, repoints the leaf PD entry to the fresh copy frame RW, invlpg, marks handled) + `amni_sub_cowfault_probe` (builds an identity map with the test page read-only, pre-copies pp→cp, installs the IDT with the #PF gate, sets CR0.WP, CR3-switches, writes the RO page → fault → handled → retry, restores CR3/IDT/CR0, verifies the six conditions). Exposed via ioctl 0x41570011; `cowfault.c` triggers it and prints the marker. 2MiB pages are aligned at runtime from a 6MiB BSS buffer (static 2MiB alignment exceeds the 8KiB compiler max). **Vote: yes.**

## Pathfinder
A working fault-driven COW page is the keystone of the Electron unlock — node's fork can now copy only the pages a child actually writes, instead of eagerly copying 52MiB+. The next steps (frame allocator for arbitrary copies, then wiring node's regions through this handler on fork) build directly on this proven primitive. The hardest, riskiest piece just went green on the first real run. **Vote: yes — the unlock's keystone is in.**

## Verdict
**Unanimous (5/5):** ship the gated #PF-driven COW-page probe. A vector-14 handler catches a write fault on a read-only page and performs copy-on-write (PTE repointed to a fresh copy, retry succeeds, original untouched); verified by six strict conditions (trap_vec==14, handled, write-in-copy, copy preserved, original unchanged) — a serial-verified kernel-probe result (`cowfault-17 vec=14`). Fully gated behind ioctl 0x41570011; boot/node/inputtest/cow2/all probes re-verified green. Honest note: this proves the COW-fault PRIMITIVE in a self-contained probe; integrating it into node's real fork (per-region marking + a frame allocator) is the next staged step.
