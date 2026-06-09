# Guardian Council — v3.31.0 fix the #UD at 0xA0000 (Node/V8 init) via syscall trace

**Task:** instrument the syscalls before Node's #UD at 0xA0000; find + fix the cause; push Node further. Don't regress; boot_smoke green; suite >=5399.

## Architect
Add a gated syscall-number serial trace in linuxabi (lxtr; on only for dynamic binaries via amni_linux_set_trace(ser_putc, has_interp)), since OVMF halts on the #UD (can't print after). The trace pinned the last syscalls before the fault: ...mmap, getpid, capget, fstat, rt_sigprocmask, rt_sigaction -> #UD. Root cause: the v3.30 rt_sigaction oldact-zeroing wrote a FIXED 152 bytes, but musl's kernel `sigaction` struct (ksa_old, a stack local) is only ~32 bytes -> 120-byte stack overflow -> smashed return address -> jump to 0xA0000. **Approve.**

## Sentinel
Honest + self-correcting: this fixes a bug I introduced. The fix zeroes exactly `24 + sigsetsize` (kernel struct = handler+flags+restorer+mask), which is the correct rt_sigaction ABI and cannot overflow. #UD verified gone. Node now cleanly reaches the earlier PlatformInit `(s.flags) != (-1)` assertion (previously masked by the overflow's side effects) -- reported plainly as the next gap, not hidden. capget(125) was the only unimplemented syscall Node used -> implemented (zero data, return 0). Speculative auxv additions reverted (broke test_linuxabi's pinned 20/22-slot layout + didn't help). **Approve.**

## Scholar
x86-64 kernel rt_sigaction oldact = { sa_handler(8), sa_flags(8), sa_restorer(8), sa_mask(sigsetsize) }; sigsetsize = a3 (musl passes 8). Zeroing 24+a3 matches what the kernel writes. capget(hdrp,datap): zero datap (2x{eff,perm,inh} u32), return 0 = no caps. **Approve.**

## Engineer
linuxabi.c: lxtr trace + amni_linux_set_trace + rt_sigaction(13) zero 24+a3 + capget(125); efi_main.c wires amni_linux_set_trace(ser_putc, has_interp); auxv additions reverted. suite 5399/0 incl test_linuxabi; boot_smoke + busybox + dynhello green. **Approve.**

## Pathfinder
The #UD was a self-inflicted overflow -- now correct. The remaining PlatformInit assertion is a focused musl/Node sigaction-flags-offset question (trace the exact a1/a2/a3 next). Node still loads its whole closure + runs init; one assertion from progressing. **Approve.**

## Verdict
**5/5 APPROVE.** Syscall trace -> found + fixed the oldact-overflow #UD (correct 24+sigsetsize) + capget(125); auxv reverted (test). #UD gone; Node reaches the PlatformInit sigaction assertion = next gap. boot_smoke green; suite >=5399.
