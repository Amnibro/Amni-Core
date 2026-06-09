# Checklist — v3.31.0 fix #UD at 0xA0000 (Node/V8 init) via syscall trace

- [x] Guardian council (5/5) + backups *.v3.31.0.bak (exec.h, efi_syscalls.c, linuxabi.c, qnode.ps1)
- [x] linuxabi.c: gated syscall-number trace (lxtr + amni_linux_set_trace(ser_putc,on); g_lx_systrace); linuxabi.h decl; efi_main wires it (on for has_interp dynamic binaries)
- [x] Trace pinned pre-#UD syscalls: ...mmap, getpid(39), capget(125), fstat(5)x3, rt_sigprocmask(14), rt_sigaction(13) -> #UD at 0xA0000
- [x] ROOT CAUSE: v3.30 rt_sigaction oldact-zeroing wrote 152 bytes; musl kernel sigaction struct ~32 bytes -> stack overflow -> smashed return -> jump 0xA0000. FIX: zero exactly 24+sigsetsize (a3)
- [x] capget(125) implemented (zero datap, return 0) -- the only unimplemented syscall Node used
- [x] #UD VERIFIED GONE (qnode: X64 Exception absent); Node now reaches PlatformInit (s.flags)!=(-1) assertion = next gap (reported honestly)
- [x] Reverted speculative auxv additions (broke test_linuxabi 20/22-slot layout + didn't fix the assertion)
- [x] run_tests 5399/0 incl test_linuxabi; boot_smoke PASS; busybox + dynhello regression OK
- [x] docs/node_plan.md: #UD root cause + fix + next gap (PlatformInit sigaction assertion)
- [x] changelog + arch-map + memory + version bump 3.31.0
- [x] refresh USB D: (build_all THEN copy)
- [x] commit + push origin/master
