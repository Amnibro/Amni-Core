# Guardian Council — v3.53.0: chase the JIT-off LLInt `#PF` (uninitialized JSC pointer)

**Question:** With `BUN_JSC_useJIT=0`, native Claude Code runs JSC's interpreter (LLInt) and faults: `#PF` at `RIP=0x07FFFFFF`, `CR2=0xFFFFFFFFB3AFAFAF` — a 0xAF-poison-fill dereference (a JSC struct field that was never initialized). Which allocation is poisoned, and which syscall return we serve wrongly leaves it uninitialized?

- **Architect:** Instrument, don't guess. Re-add the inline first-N syscall trace + `[OPEN]`/`[RD]` genesis (capped) with the JIT off, and read the LAST syscalls + file opens immediately before the `#PF`. The 0xAF fill is JSC's deliberate poison for uninitialized memory, so a pointer/field was allocated but never written — the syscall right before the fault, or a `/proc`/`/sys` read we serve empty, is the likely culprit.

- **Sentinel:** Keep the probe non-destructive and reversible. `BUN_JSC_useJIT=0` goes in both env arrays as a diagnostic and MUST be reverted before commit unless it proves to be the verified path to the version output (then document it as a TCG-workaround). All trace scaffolding is stripped before commit; the heartbeat stays. No paging/boot change → regressions green.

- **Scholar:** The fault address structure is a clue: `RIP=0x07FFFFFF` is one byte below `0x08000000` (128MB), and JSC's LLInt/heap allocations sit on 32/64/128MB boundaries. A computed-goto or a jump table indexed by a poisoned value would land at such a boundary. The poison `0xB3AFAFAF` in `CR2` means a *data* pointer (not the instruction) was 0xAF-filled — so a struct JSC reads (an options table, a VM field, a thread-context) holds poison where a real address belongs.

- **Engineer:** Likely suspects for the missing init, in order: (1) a `/proc/sys/*` or `/sys/*` file JSC/Bun reads for a numeric config (we serve empty → JSC keeps the poisoned default); (2) `getrandom`/`clock`/`sysconf` returning something JSC range-checks then skips initializing; (3) an `mmap`/`mprotect`/`madvise` whose return JSC stores as a base then never validates; (4) a TLS/`arch_prctl` or `set_robust_list` detail. The trace's last-syscall-before-fault names it. Then serve that piece faithfully so the field gets a real value.

- **Pathfinder:** This is the tractable path to the version output. If serving the missing piece clears the `#PF` and claude prints `2.1.170 (Claude Code)` (interpreter mode), that's THE milestone — native Claude Code talks on Amni-Core — a huge verified step even with JIT-on still a real-hardware item. If it reveals a deeper chain, ship the one fix that advances it and scope the next.

**Verdict (unanimous):** Probe with JIT off + capped traces, read the last syscalls/opens before the poison `#PF`, identify the uninitialized field's feeding syscall, implement it faithfully, verify how far claude advances. Strip scaffolding + revert the JIT flag before commit (unless it's the verified milestone path). No paging/boot change → regressions stay green.
