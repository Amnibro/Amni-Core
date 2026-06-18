# Preemptive threading — status + the substrate path (2026-06-18)

## Proven (works under Boot Services)
- **IDT hooking** (v3.370): the firmware IDT (base via `sidt`, 256 entries) is writable; a custom handler installed in a vector runs. `amni_preempt_seed()`.
- **Async APIC-timer interrupts** (v3.371): the local APIC timer (base MSR `IA32_APIC_BASE`=0xFEE00000), programmed periodic (LVT 0x320, divide 0x3E0, init-count 0x380, SVR 0xF0 bit8), with `sti`, fires a handler **on its own** — `g_tick` climbs without a manual `int`. Fully restores (mask LVT, APIC regs, IDT, RFLAGS); 0 faults, OS stable. `amni_preempt_timer()`.

So the **mechanism** to take the CPU back from non-yielding code is proven.

## The wall: preemptive context-switch HANGS under Boot Services
`amni_pre_test()` (dormant, `(void)amni_pre_test;`) implements a real preemptive
scheduler: two kernel threads that spin forever (`pre_thread_a/b`), a context-
switch ISR `preempt_isr` (push all GP regs → EOI → `amni_pre_sched(rsp)` picks
the next thread's saved rsp → switch rsp → pop GP regs → `iretq`), and seeded
stacks (`pre_seed`: a fake `iretq` frame + 15 zeroed GP regs). Booting it
**HANGS** (no fault, but the test never completes/returns to main) — the
firmware shares the machine (its own timer/TPL/event model + interrupted
firmware state), so switching contexts out from under it under Boot Services is
fragile. This mirrors the GPU active-display wall (OVMF GOP) — both remaining
giant-gates converge on the same answer.

## PROVEN in substrate mode (v3.373)
The substrate already had the full answer: **S4b** (`kgo2`/`ksched`) does
`kgo_exit_firmware()` (ExitBootServices) → `amni_sub_takeover_install()` (our
GDT/IDT/paging) → render directly to `gG.fb` → `amni_sub_start_preempt(b,c)` +
`thread_a`. Verified via a gated boot-test (`g_kgo2_boottest`): the screenshot
(`shots/shot22.png`) shows **"AMNI-CORE PREEMPTIVE SCHEDULER — NO FIRMWARE"**
with 3 forever-spinning threads (no yields) time-sliced near-equally by the timer
(A:708M B:696M C:692M, within 2%), 0 faults. **Both giant-gates resolved at
once**: preemptive threading works, and the OS owns the display (no OVMF GOP).

## The clean home: SUBSTRATE MODE
Both preemptive scheduling and the active GPU display are clean **after
`ExitBootServices`**, when the OS owns the IDT + APIC + paging + scheduler
(substrate S0–S5 exist, see [[project_amni_core_substrate_pivot]], behind a
command so USB still boots). The preemptive-scheduler code above is dormant-ready
to move into the substrate path: install `preempt_isr` in the OS's own IDT,
program the OS's APIC timer, and the `amni_kth_*` cooperative scheduler becomes
preemptive (the timer ISR drives `amni_pre_sched`/a real scheduler). That breaks
the non-yielding spins (aws-lc entropy that walled Amni-Browse, the 7zFM
WM_CREATE loop) cleanly.

## Next
Run the desktop + apps in substrate mode (post-ExitBootServices) where the OS
owns the hardware — the convergence point for active GPU display + preemptive
threading + (far out) GL/virgl for the GUI giants.
