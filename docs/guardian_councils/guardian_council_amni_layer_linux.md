# Guardian Council — Amni-Layer: Linux personality toehold (v2.52.0)

**Task:** Run a REAL Linux binary (Linux syscall ABI, not our api-table format) on Amni-Core
in the NORMAL bootable OS -- the first rung toward Node -> Claude Code on the OS.

- **Architect:** Reuse everything: loader_elf loads a real Linux static-PIE ELF identically to
  ours (same ET_DYN format -- build.sh already targets x86_64-linux-elf -static-pie). The ONLY
  new thing is the runtime: real binaries use the `syscall` instruction, ours call an api table.
  So add a Linux ABI module (`linuxabi.c`): SYSCALL/SYSRET MSR setup, an asm entry that traps
  the guest's `syscall`, and a dispatcher that routes Linux syscall numbers -> the EXISTING
  gKernelApi (sys_write already goes to terminal+serial). Output + brk/mmap reuse gKernelApi.
- **Sentinel:** We run ring0; `syscall` traps to LSTAR fine at CPL0 but `sysret` forces CPL3 --
  so DON'T sysret; the handler restores RFLAGS (r11) + `jmp *rcx` (guest return RIP) staying
  ring0. Preserve the guest regs the Linux ABI promises (everything except rax/rcx/r11) -- save
  args to globals + restore after the C call (which clobbers Win64 volatiles). Set STAR's
  SYSCALL_CS = current CS so the CS load is a no-op under firmware's GDT. REVERSIBLE: save +
  restore EFER/STAR/LSTAR/FMASK around the run (firmware doesn't use SYSCALL, so safe). FMASK
  clears IF in the handler (no reentrancy). Runs under boot services -> normal OS, returns to
  shell, boot_smoke untouched.
- **Scholar:** Linux x86-64 syscall ABI: nr=rax, args rdi/rsi/rdx/r10/r8/r9, ret=rax, the
  `syscall` instr clobbers rcx(=ret RIP)+r11(=RFLAGS); all other regs preserved by the kernel.
  Process entry: rsp 16-aligned, [rsp]=argc, then argv/NULL/envp/NULL/auxv(AT_NULL). exit=60,
  exit_group=231, write=1, read=0, brk=12, mmap=9, arch_prctl=158.
- **Engineer:** Build a tiny REAL fixture `programs/linuxhello` (raw `syscall` write+exit, NO
  crt0_amni). `linux <file>` command loads like `run` then `amni_linux_run`. Host-test the pure
  dispatcher (`amni_linux_dispatch`) with a mock api: write routes + captures, exit sets the
  flag+code, unknown -> -ENOSYS. Verify live: `linux linuxhello` prints "Hello from a REAL Linux
  ELF on Amni-Core" in QEMU -> screenshot. If it faults, report which syscall it reached.
- **Pathfinder:** This is the doorway. From here: dynamic linking (ld-linux) -> libc/busybox ->
  Node -> Claude Code -> telemetry. Each rung verifiable, OS stays bootable + click/type usable.

**Verdict (5/5):** Add the Linux ABI (SYSCALL MSRs + handler + dispatcher over gKernelApi) +
a `linux` command + a real Linux fixture; host-test the dispatcher, verify the real binary runs
live in QEMU. Ship v2.52.0. Honest: minimal syscall set + ring0 jmp-back (no userspace yet);
real glibc binaries need fuller auxv/syscalls next.
